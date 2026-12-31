/*
 * mod-tofu-exchange: the two goblins on the Trader's Gilded Brutosaur (mount 402265; Chris, 2026-12-30).
 *   Tilly Vaultwick <Caravan Concierge>, creature 900149: auction house, mailbox, bank, and guild bank, one gossip option each.
 *   Gizzy Coinwhistle <Gizzlo's Daughter>, creature 900150: the services of Gizzlo Coinwhistle on the same ledgers, in her own words (tofu_exchange_voice.h).
 * Both are passengers (vehicle_template_accessory of mod-tofu-retail-collection) and run the core's AI of the mammoth's vendors (ScriptName npc_traveler_mammoth_vendor: they stay a few seconds when the mount goes, and speak), so their gossip comes through the AllCreatureScript hooks here.
 *
 * Tilly's flags (gossip 1, banker, auctioneer, mailbox) are what the core checks for every action in those windows. The core and the client both want a gameobject for a guild bank, never a creature, so her fourth option puts a small guild vault (gameobject VAULT) next to the player for VAULT_SECONDS and then sends that player SMSG_GAMEOBJECT_CUSTOM_ANIM for it with animation 4. The stock client ignores every animation above 3. A Wow.exe patched by the Tofu launcher takes 4 as "use this guild vault" and opens the window (repo patches, client/Tofu, "guild vault from a menu"). On any other client the vault is there to be clicked. A player has one such vault at most.
 */

#include "tofu_exchange.h"
#include "tofu_exchange_voice.h"

#include "AllCreatureScript.h"
#include "Creature.h"
#include "GameObject.h"
#include "GossipDef.h"
#include "Map.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedGossip.h"
#include "WorldPacket.h"
#include "WorldSession.h"

#include <chrono>
#include <cmath>
#include <list>

namespace TofuExchange::Gilded
{
    constexpr uint32 NPC_TILLY = 900149;
    constexpr uint32 TEXT_TILLY = 900337;
    constexpr uint32 VAULT = 900042;                     // gameobject_template, type 34 (guild bank)
    constexpr uint32 VAULT_SECONDS = 180;
    constexpr float VAULT_DISTANCE = 4.5f;               // to the player's right
    constexpr uint32 ANIM_OPEN_VAULT = 4;                // the patched client's signal
    constexpr std::chrono::milliseconds OPEN_AFTER = std::chrono::milliseconds(400);   // the client must know the vault before the signal

    constexpr uint32 SENDER_TILLY = 80;                  // action = one of these
    enum Service : uint32 { AUCTION, MAIL, BANK, GUILD_BANK };

    void ShowTilly(Player* player, Creature* creature)
    {
        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GOSSIP_ICON_MONEY_BAG, "Auction House", SENDER_TILLY, AUCTION);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Mailbox", SENDER_TILLY, MAIL);
        AddGossipItemFor(player, GOSSIP_ICON_MONEY_BAG, "Bank", SENDER_TILLY, BANK);
        AddGossipItemFor(player, GOSSIP_ICON_TABARD, "Guild Bank", SENDER_TILLY, GUILD_BANK);
        SendGossipMenuFor(player, TEXT_TILLY, creature->GetGUID());
    }

    void OpenVault(Player* player, Creature* creature)
    {
        if (!player->GetGuildId())
        {
            creature->Whisper("A guild bank needs a guild, " + player->GetName() + ". I checked under every name you've ever used.", LANG_UNIVERSAL, player);
            return;
        }

        std::list<GameObject*> old;
        player->GetGameObjectListWithEntryInGrid(old, VAULT, 100.0f);
        for (GameObject* go : old)
            if (go->GetOwnerGUID() == player->GetGUID())
                player->RemoveGameObject(go, true);

        float angle = player->GetOrientation() - float(M_PI) / 2.0f;
        float x = player->GetPositionX() + VAULT_DISTANCE * std::cos(angle);
        float y = player->GetPositionY() + VAULT_DISTANCE * std::sin(angle);
        float z = player->GetPositionZ();
        player->UpdateAllowedPositionZ(x, y, z);
        if (std::fabs(z - player->GetPositionZ()) > 3.0f)
            z = player->GetPositionZ();                  // a cliff, or a bridge

        float facing = Position::NormalizeOrientation(angle + float(M_PI));     // toward the player
        GameObject* vault = player->SummonGameObject(VAULT, x, y, z, facing, 0.0f, 0.0f, std::sin(facing / 2.0f), std::cos(facing / 2.0f), VAULT_SECONDS);
        if (!vault)
            return;

        ObjectGuid guid = vault->GetGUID();
        player->m_Events.AddEventAtOffset([player, guid]()
        {
            if (!player->IsInWorld() || !player->GetMap()->GetGameObject(guid))
                return;
            WorldPacket data(SMSG_GAMEOBJECT_CUSTOM_ANIM, 8 + 4);
            data << guid;
            data << uint32(ANIM_OPEN_VAULT);
            player->SendDirectMessage(&data);
        }, OPEN_AFTER);
        creature->Whisper("One guild vault, freshly dusted, right beside us. If it won't open by itself, " + player->GetName() + ", give it a click.", LANG_UNIVERSAL, player);
    }

    void SelectTilly(Player* player, Creature* creature, uint32 service)
    {
        CloseGossipMenuFor(player);
        WorldSession* session = player->GetSession();
        switch (service)
        {
            case AUCTION:
                session->SendAuctionHello(creature->GetGUID(), creature);
                break;
            case MAIL:
                session->SendShowMailBox(creature->GetGUID());
                break;
            case BANK:
                session->SendShowBank(creature->GetGUID());
                break;
            case GUILD_BANK:
                OpenVault(player, creature);
                break;
            default:
                break;
        }
    }
}

using namespace TofuExchange;

class TofuExchangeGildedPassengers : public AllCreatureScript
{
public:
    TofuExchangeGildedPassengers() : AllCreatureScript("TofuExchangeGildedPassengers") { }

    bool CanCreatureGossipHello(Player* player, Creature* creature) override
    {
        if (!player || !creature)
            return false;
        if (creature->GetEntry() == Voice::NPC_GIZZY)
            Broker::Hello(player, creature);
        else if (creature->GetEntry() == Gilded::NPC_TILLY)
            Gilded::ShowTilly(player, creature);
        else
            return false;
        return true;
    }

    bool CanCreatureGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (!player || !creature)
            return false;
        if (creature->GetEntry() == Voice::NPC_GIZZY)
            Broker::Select(player, creature, sender, action);
        else if (creature->GetEntry() == Gilded::NPC_TILLY && sender == Gilded::SENDER_TILLY)
            Gilded::SelectTilly(player, creature, action);
        else
            return false;
        return true;
    }
};

void AddSC_tofu_exchange_gilded()
{
    new TofuExchangeGildedPassengers();
}
