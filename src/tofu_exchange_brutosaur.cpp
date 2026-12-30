/*
 * mod-tofu-exchange: the Mighty Caravan Brutosaur, sold by Meezlo Coinwhistle for 5,000,000 gold in Steamwheedle Doubloons (Chris, 2026-12-30).
 *
 * Meezlo (creature 900084) and her menus are rows of the internal repo's tofu_2026_12_14_04_coinwhistle_boxes.sql, run by the core. One option of her rumors page (gossip menu 900078) has OptionType 7 (spirit guide, which she is not, and which the core shows without a check), so a select of that type on her is ours: this script answers it with the page below.
 * The page is npc_text 900318 to 900321, the same story with another last paragraph, which names the doubloons in the player's bags. The number is drawn by the client from world states (the text's $<id>w, as in the stock texts of the Ahn'Qiraj war effort), sent just before the page, because the client keeps an npc_text it has once read:
 *   900318 none; 900319 below a million ($900000w is the thousands); 900320 a million and more ($900000w the millions, $900001w to $900003w the three digits of the thousands); 900321 the player has the mount.
 * Buying takes doubloons from the bags only, largest first, with change in doubloons (Notes::Spend), never gold: the price is far above the gold cap. It is refused for a character that knows the mount or holds its item, because the item binds.
 * On while the Coinwhistle Mint is (TofuExchange.Enable and TofuExchange.Notes.Enable). Bots never talk to Meezlo.
 */

#include "tofu_exchange_notes.h"

#include "AllCreatureScript.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "GossipDef.h"
#include "Item.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedGossip.h"

#include <string>

namespace TofuExchange::Brutosaur
{
    constexpr uint32 NPC_MEEZLO = 900084;
    constexpr uint32 MENU_RUMORS = 900078;
    constexpr uint32 MOUNT = 401039;                     // item and spell share the ID
    constexpr uint32 PRICE_GOLD = 5000000;               // the npc_text and the option say it too

    constexpr uint32 TEXT_NONE = 900318;
    constexpr uint32 TEXT_THOUSANDS = 900319;
    constexpr uint32 TEXT_MILLIONS = 900320;
    constexpr uint32 TEXT_OWNED = 900321;

    constexpr uint32 STATE_HEAD = 900000;                // then three more, one digit each

    constexpr uint32 SENDER_BUY = 70;
    constexpr uint32 SENDER_BACK = 71;

    bool Owns(Player* player)
    {
        return player->HasSpell(MOUNT) || player->HasItemCount(MOUNT, 1, true);
    }

    void Whisper(Player* player, Creature* creature, std::string const& text)
    {
        creature->Whisper(text, LANG_UNIVERSAL, player);
    }

    // Sends the numbers the text shows and says which text shows them.
    uint32 PrepareText(Player* player)
    {
        if (Owns(player))
            return TEXT_OWNED;
        uint32 thousands = uint32(Notes::HeldGold(player) / 1000);
        if (!thousands)
            return TEXT_NONE;
        if (thousands < 1000)
        {
            player->SendUpdateWorldState(STATE_HEAD, thousands);
            return TEXT_THOUSANDS;
        }
        player->SendUpdateWorldState(STATE_HEAD, thousands / 1000);
        player->SendUpdateWorldState(STATE_HEAD + 1, thousands / 100 % 10);
        player->SendUpdateWorldState(STATE_HEAD + 2, thousands / 10 % 10);
        player->SendUpdateWorldState(STATE_HEAD + 3, thousands % 10);
        return TEXT_MILLIONS;
    }

    void ShowPage(Player* player, Creature* creature)
    {
        uint32 text = PrepareText(player);
        ClearGossipMenuFor(player);
        if (text != TEXT_OWNED)
            AddGossipItemFor(player, GOSSIP_ICON_MONEY_BAG, "I'll take it: 5,000,000 gold, in Steamwheedle Doubloons only.", SENDER_BUY, 0, "Pay 5,000,000 gold in Steamwheedle Doubloons for the Mighty Caravan Brutosaur? Meezlo takes doubloons from your bags, never gold from your purse. No refunds. It needs a Riding skill of 300.", 0, false);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Back", SENDER_BACK, 0);
        SendGossipMenuFor(player, text, creature->GetGUID());
    }

    void Buy(Player* player, Creature* creature)
    {
        if (Owns(player))
            return;

        uint64 missing = 0;
        switch (Notes::CanSpend(player, PRICE_GOLD, 1, missing))
        {
            case Notes::Payment::SHORT:
                Whisper(player, creature, "You're " + Notes::Commas(missing) + " gold short in doubloons, " + player->GetName() + ". Purse gold doesn't count, and neither does what's in your bank. Gizzlo strikes the coins, if you have the gold.");
                return;
            case Notes::Payment::NO_SPACE:
                Whisper(player, creature, "Make some room first, " + player->GetName() + ". You need " + std::to_string(missing) + " more free bag slot" + (missing == 1 ? "" : "s") + ".");
                return;
            default:
                break;
        }

        ItemPosCountVec dest;
        if (InventoryResult msg = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, MOUNT, 1); msg != EQUIP_ERR_OK)
        {
            player->SendEquipError(msg, nullptr, nullptr, MOUNT);
            return;
        }
        Item* item = player->StoreNewItem(dest, MOUNT, true);
        if (!item)
            return;

        std::string taken, change;
        if (!Notes::Spend(player, PRICE_GOLD, taken, change))
        {
            // Cannot happen after CanSpend; never leave a free one behind.
            player->DestroyItem(item->GetBagSlot(), item->GetSlot(), true);
            LOG_ERROR("module", "mod-tofu-exchange: {} ({}): brutosaur payment failed, nothing sold.", player->GetName(), player->GetGUID().GetCounter());
            return;
        }
        player->SendNewItem(item, 1, true, false);

        // The coins and the mount are saved together, so a crash cannot keep one and lose the other.
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        player->SaveInventoryAndGoldToDB(trans);
        CharacterDatabase.CommitTransaction(trans);

        Whisper(player, creature, "Sold! She likes melons, " + player->GetName() + ", and she remembers who brings them. Don't park her on anything you're fond of." + (change.empty() ? "" : " And your change: " + change + "."));
        LOG_INFO("module", "mod-tofu-exchange: {} ({}): bought the Mighty Caravan Brutosaur for {}, change {}.", player->GetName(), player->GetGUID().GetCounter(), taken, change.empty() ? "none" : change);
    }
}

using namespace TofuExchange;

class TofuExchangeBrutosaurSeller : public AllCreatureScript
{
public:
    TofuExchangeBrutosaurSeller() : AllCreatureScript("TofuExchangeBrutosaurSeller") { }

    bool CanCreatureGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        if (!player || !creature || creature->GetEntry() != Brutosaur::NPC_MEEZLO || !Notes::Enabled())
            return false;

        if (sender == Brutosaur::SENDER_BUY)
        {
            Brutosaur::Buy(player, creature);
            Brutosaur::ShowPage(player, creature);
            return true;
        }
        if (sender == Brutosaur::SENDER_BACK)
        {
            player->PrepareGossipMenu(creature, Brutosaur::MENU_RUMORS);
            player->SendPreparedGossip(creature);
            return true;
        }
        // The core gives an option from the database sender 0 and its OptionType as the action.
        if (!sender && action == GOSSIP_OPTION_SPIRITGUIDE)
        {
            Brutosaur::ShowPage(player, creature);
            return true;
        }
        return false;
    }
};

void AddSC_tofu_exchange_brutosaur()
{
    new TofuExchangeBrutosaurSeller();
}
