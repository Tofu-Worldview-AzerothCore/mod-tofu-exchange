/*
 * mod-tofu-exchange: the goblins of the Trader's Gilded Brutosaur (mount 402265; Chris, 2026-12-30 and 2027-01-01).
 *   Tilly Coinwhistle <Coinwhistle VIP Services>, creature 900149: auction house, mailbox, bank, and guild bank, one gossip option each.
 *   Gizzy Coinwhistle <Coinwhistle Heiress>, creature 900150: Vezzla and Rozzik's daughter, with the services of Gizzlo Coinwhistle on the same ledgers, in her own words (tofu_exchange_voice.h).
 *   Duncat Vault <Gizzy's Bodyguard>, creature 900201: cosmetic only. He rides a raptor beside the brutosaur while Gizzy is seated, gets down and walks to her at the dismount, and goes when she goes. He is nobody's pet or guardian.
 * Tilly and Gizzy are passengers (vehicle_template_accessory of mod-tofu-retail-collection) and run the core's AI of the mammoth's vendors (ScriptName npc_traveler_mammoth_vendor: they stay a few seconds when the mount goes, and speak), so their gossip comes through the AllCreatureScript hooks here.
 *
 * Tilly's flags (gossip 1, banker, auctioneer, mailbox) are what the core checks for every action in those windows. A guild bank is different: every guild bank request names a banker, and the core accepts only a guild vault gameobject. So her fourth option sends the player SMSG_GAMEOBJECT_CUSTOM_ANIM for Tilly herself with animation 4, which a Wow.exe patched by the Tofu launcher takes as "use this banker" (repo patches, client/Tofu, "guild bank from a menu"), and TofuExchangeGildedBanker answers the requests that name her, with the same checks and the same Guild calls as the core's handlers (game/Handlers/GuildHandler.cpp). Keep the two in step when the core changes those handlers.
 */

#include "tofu_exchange.h"
#include "tofu_exchange_voice.h"

#include "AllCreatureScript.h"
#include "Creature.h"
#include "CreatureScript.h"
#include "GossipDef.h"
#include "Guild.h"
#include "GuildPackets.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"

#include <cmath>

namespace TofuExchange::Gilded
{
    constexpr uint32 NPC_TILLY = 900149;
    constexpr uint32 TEXT_TILLY = 900337;
    constexpr uint32 ANIM_OPEN_BANK = 4;                 // the patched client's signal

    constexpr uint32 NPC_DUNCAT = 900201;
    constexpr uint32 DISPLAY_RAPTOR = 14344;             // Swift Olive Raptor
    constexpr float ESCORT_DISTANCE = 6.0f;              // clear of the brutosaur's flank
    constexpr float ESCORT_ANGLE = float(M_PI) * 0.6f;   // behind her left shoulder
    constexpr float HEEL_DISTANCE = 1.0f;                // on foot, beside Gizzy
    constexpr float LEASH = 40.0f;                       // farther than this, he is moved to the rider
    constexpr uint32 ESCORT_TICK = 250;
    constexpr float CATCH_UP = 1.15f;                    // times the rider's run speed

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

    void OpenGuildBank(Player* player, Creature* creature)
    {
        if (!player->GetGuildId())
        {
            creature->Whisper("A guild bank needs a guild, " + player->GetName() + ". I checked under every name you've ever used.", LANG_UNIVERSAL, player);
            return;
        }

        WorldPacket data(SMSG_GAMEOBJECT_CUSTOM_ANIM, 8 + 4);
        data << creature->GetGUID();
        data << uint32(ANIM_OPEN_BANK);
        player->SendDirectMessage(&data);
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
                OpenGuildBank(player, creature);
                break;
            default:
                break;
        }
    }

    // Reads a guild bank request without consuming the core's copy. True when it names Tilly and the player can reach her, which makes it ours.
    template <class Request>
    bool NamesTilly(Player* player, Request& request)
    {
        request.Read();
        return request.Banker.IsCreatureOrVehicle() && request.Banker.GetEntry() == NPC_TILLY && player->CanUseGameObjectNow() && player->GetNPCIfCanInteractWith(request.Banker, UNIT_NPC_FLAG_NONE);
    }

    // The core's guild bank handlers with Tilly in the place of the vault. Returns true when the request was handled here.
    bool HandleBank(WorldSession* session, Player* player, WorldPacket const& packet)
    {
        switch (packet.GetOpcode())
        {
            case CMSG_GUILD_BANKER_ACTIVATE:
            {
                WorldPackets::Guild::GuildBankActivate request{WorldPacket(packet)};
                if (!NamesTilly(player, request))
                    return false;
                if (Guild* guild = player->GetGuild())
                    guild->SendBankTabsInfo(session, request.FullUpdate);
                else
                    Guild::SendCommandResult(session, GUILD_COMMAND_VIEW_TAB, ERR_GUILD_PLAYER_NOT_IN_GUILD);
                return true;
            }
            case CMSG_GUILD_BANK_QUERY_TAB:
            {
                WorldPackets::Guild::GuildBankQueryTab request{WorldPacket(packet)};
                if (!NamesTilly(player, request))
                    return false;
                if (Guild* guild = player->GetGuild())
                    guild->SendBankTabData(session, request.Tab, request.FullUpdate);
                return true;
            }
            case CMSG_GUILD_BANK_DEPOSIT_MONEY:
            {
                WorldPackets::Guild::GuildBankDepositMoney request{WorldPacket(packet)};
                if (!NamesTilly(player, request))
                    return false;
                if (request.Money && player->HasEnoughMoney(request.Money))
                    if (Guild* guild = player->GetGuild())
                        guild->HandleMemberDepositMoney(session, request.Money);
                return true;
            }
            case CMSG_GUILD_BANK_WITHDRAW_MONEY:
            {
                WorldPackets::Guild::GuildBankWithdrawMoney request{WorldPacket(packet)};
                if (!NamesTilly(player, request))
                    return false;
                if (request.Money)
                    if (Guild* guild = player->GetGuild())
                        guild->HandleMemberWithdrawMoney(session, request.Money);
                return true;
            }
            case CMSG_GUILD_BANK_SWAP_ITEMS:
            {
                WorldPackets::Guild::GuildBankSwapItems request{WorldPacket(packet)};
                if (!NamesTilly(player, request))
                    return false;
                Guild* guild = player->GetGuild();
                if (!guild)
                    return true;

                if (request.BankOnly)
                {
                    guild->SwapItems(player, request.BankTab1, request.BankSlot1, request.BankTab, request.BankSlot, request.BankItemCount);
                    return true;
                }

                uint8 playerBag = NULL_BAG;
                uint8 playerSlotId = NULL_SLOT;
                uint8 toChar = 1;
                uint32 splitedAmount = 0;
                if (!request.AutoStore)
                {
                    playerBag = request.ContainerSlot;
                    playerSlotId = request.ContainerItemSlot;
                    toChar = request.ToSlot;
                    splitedAmount = request.StackCount;
                }

                if (!Player::IsInventoryPos(playerBag, playerSlotId) && !(playerBag == NULL_BAG && playerSlotId == NULL_SLOT))
                    player->SendEquipError(EQUIP_ERR_NONE, nullptr);
                else
                    guild->SwapItemsWithInventory(player, toChar != 0, request.BankTab, request.BankSlot, playerBag, playerSlotId, splitedAmount);
                return true;
            }
            case CMSG_GUILD_BANK_BUY_TAB:
            {
                WorldPackets::Guild::GuildBankBuyTab request{WorldPacket(packet)};
                if (!NamesTilly(player, request))
                    return false;
                if (Guild* guild = player->GetGuild())
                    guild->HandleBuyBankTab(session, request.BankTab);
                return true;
            }
            case CMSG_GUILD_BANK_UPDATE_TAB:
            {
                WorldPackets::Guild::GuildBankUpdateTab request{WorldPacket(packet)};
                if (!NamesTilly(player, request))
                    return false;
                if (!request.Name.empty() && !request.Icon.empty())
                    if (Guild* guild = player->GetGuild())
                        guild->HandleSetBankTabInfo(session, request.BankTab, request.Name, request.Icon);
                return true;
            }
            default:
                return false;
        }
    }

    struct Escort : public DataMap::Base
    {
        ObjectGuid duncat;
    };

    // Gizzy is seated: Duncat is beside her.
    void KeepEscort(Creature* gizzy)
    {
        Unit* mount = gizzy->GetVehicleBase();
        if (!mount)
            return;

        Escort* escort = gizzy->CustomData.GetDefault<Escort>("tofuEscort");
        if (escort->duncat && ObjectAccessor::GetCreature(*gizzy, escort->duncat))
            return;

        Position at = mount->GetNearPosition(ESCORT_DISTANCE, ESCORT_ANGLE);
        if (Creature* duncat = gizzy->SummonCreature(NPC_DUNCAT, at, TEMPSUMMON_MANUAL_DESPAWN))
        {
            duncat->AI()->SetGUID(gizzy->GetGUID());
            escort->duncat = duncat->GetGUID();
        }
    }
}

struct npc_tofu_duncat : public ScriptedAI
{
    npc_tofu_duncat(Creature* creature) : ScriptedAI(creature) { }

    void SetGUID(ObjectGuid const& guid, int32 /*id*/) override { _gizzy = guid; }
    void MoveInLineOfSight(Unit* /*who*/) override { }
    void AttackStart(Unit* /*who*/) override { }
    void EnterEvadeMode(EvadeReason /*why*/) override { }

    void UpdateAI(uint32 diff) override
    {
        if (_timer > diff)
        {
            _timer -= diff;
            return;
        }
        _timer = TofuExchange::Gilded::ESCORT_TICK;

        Creature* gizzy = _gizzy ? ObjectAccessor::GetCreature(*me, _gizzy) : nullptr;
        if (!gizzy)
        {
            me->DespawnOrUnsummon();
            return;
        }

        if (me->GetPhaseMask() != gizzy->GetPhaseMask())
            me->SetPhaseMask(gizzy->GetPhaseMask(), true);

        if (Unit* mount = gizzy->GetVehicleBase())
        {
            if (!me->IsMounted())
                me->Mount(TofuExchange::Gilded::DISPLAY_RAPTOR);
            if (!me->IsWithinDist(mount, TofuExchange::Gilded::LEASH))
            {
                Position beside = mount->GetNearPosition(TofuExchange::Gilded::ESCORT_DISTANCE, TofuExchange::Gilded::ESCORT_ANGLE);
                me->NearTeleportTo(beside.GetPositionX(), beside.GetPositionY(), beside.GetPositionZ(), beside.GetOrientation());
                _following.Clear();
            }
            // The follow generator gives a plain summon no speed of its target's when that target is a player, so he takes the rider's, and a little more to close up.
            me->SetSpeed(MOVE_RUN, mount->GetSpeedRate(MOVE_RUN) * TofuExchange::Gilded::CATCH_UP);
            Follow(mount, TofuExchange::Gilded::ESCORT_DISTANCE, TofuExchange::Gilded::ESCORT_ANGLE);
        }
        else
        {
            if (me->IsMounted())
            {
                me->Dismount();
                me->UpdateSpeed(MOVE_RUN, false);
            }
            Follow(gizzy, TofuExchange::Gilded::HEEL_DISTANCE, float(M_PI) / 2.0f);
        }
    }

private:
    void Follow(Unit* target, float distance, float angle)
    {
        if (_following == target->GetGUID() && me->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE)
            return;
        _following = target->GetGUID();
        me->GetMotionMaster()->MoveFollow(target, distance, angle, MOTION_SLOT_ACTIVE, false, false);
    }

    ObjectGuid _gizzy;
    ObjectGuid _following;
    uint32 _timer = 0;
};

using namespace TofuExchange;

class TofuExchangeGildedPassengers : public AllCreatureScript
{
public:
    TofuExchangeGildedPassengers() : AllCreatureScript("TofuExchangeGildedPassengers") { }

    void OnAllCreatureUpdate(Creature* creature, uint32 /*diff*/) override
    {
        if (creature->GetEntry() == Voice::NPC_GIZZY)
            Gilded::KeepEscort(creature);
    }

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

class TofuExchangeGildedBanker : public ServerScript
{
public:
    TofuExchangeGildedBanker() : ServerScript("TofuExchangeGildedBanker", {SERVERHOOK_CAN_PACKET_RECEIVE}) { }

    bool CanPacketReceive(WorldSession* session, WorldPacket const& packet) override
    {
        Player* player = session ? session->GetPlayer() : nullptr;
        return !player || !Gilded::HandleBank(session, player, packet);
    }
};

void AddSC_tofu_exchange_gilded()
{
    new TofuExchangeGildedPassengers();
    new TofuExchangeGildedBanker();
    RegisterCreatureAI(npc_tofu_duncat);
}
