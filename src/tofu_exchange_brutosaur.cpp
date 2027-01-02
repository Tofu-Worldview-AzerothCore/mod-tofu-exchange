/*
 * mod-tofu-exchange: the brutosaurs that Meezlo Coinwhistle sells for Steamwheedle Doubloons (Chris, 2026-12-30). PRODUCT holds what differs between them:
 *   the Mighty Caravan Brutosaur (401039), 5,000,000 gold, for everyone;
 *   the Trader's Gilded Brutosaur (402265), 25,000,000 gold, a rumor she tells only to a character that has bought the first one from her. Its two passengers are in tofu_exchange_gilded.cpp.
 *
 * Meezlo (creature 900084) and her menus are rows of the internal repo's tofu_2026_12_14_04_coinwhistle_boxes.sql, run by the core. One option of her rumors page (gossip menu 900078) has OptionType 7 (spirit guide, which she is not, and which the core shows without a check), so a select of that type on her is ours: this script answers it with the first brutosaur's page. The second rumor has no row: this script adds the option when the rumors page opens (ShowRumors), in the free place before "Back" (OptionID 4).
 * The character's first purchase is recorded in acore_characters.character_settings (source SETTING, index 0), in the same transaction as the payment. The core loads it at login, and deletes it with the character. It needs EnablePlayerSettings = 1; without it the second rumor only lasts until the character logs out. Learning a brutosaur that someone else bought records nothing.
 * Each page is one of three npc_text rows, the same story with another last paragraph, which names the doubloons in the player's bags. The number is drawn by the client from world states (the text's $<id>w, as in the stock texts of the Ahn'Qiraj war effort), sent just before the page, because the client keeps an npc_text it has once read. From the product's first text on:
 *   +0 none; +1 below a million ($900000w is the thousands); +2 a million and more ($900000w the millions, $900001w to $900003w the three digits of the thousands).
 * Buying takes doubloons from the bags only, largest first, with change in doubloons (Notes::Spend), never gold: the prices are far above the gold cap. There is no limit: a character may buy as many as it can pay for, also when it knows the mount (Chris, 2026-12-30), because the items trade until they are learned.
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
#include "PlayerSettings.h"
#include "ScriptMgr.h"
#include "ScriptedGossip.h"

#include <string>

namespace TofuExchange::Brutosaur
{
    constexpr uint32 NPC_MEEZLO = 900084;
    constexpr uint32 MENU_RUMORS = 900078;
    constexpr uint32 STATE_HEAD = 900000;                // then three more, one digit each

    constexpr uint32 SENDER_BUY = 70;                    // action = product
    constexpr uint32 SENDER_BACK = 71;
    constexpr uint32 SENDER_SHOW = 72;                   // action = product

    constexpr char const* SETTING = "mod-tofu-exchange"; // character_settings; index 0 = has bought the Mighty Caravan Brutosaur

    struct Product
    {
        uint32 mount;                                    // item and spell share the ID
        uint32 priceGold;                                // the npc_text says it too
        uint32 text;                                     // the first of its three npc_text rows
        uint32 riding;                                   // the Riding skill the item asks for
        char const* name;
        char const* sold;                                // Meezlo's whisper after the sale; %s is the character
    };

    constexpr uint32 CARAVAN = 0;
    constexpr uint32 GILDED = 1;

    constexpr Product PRODUCT[] =
    {
        { 401039, 5000000, 900318, 150, "Mighty Caravan Brutosaur", "Sold! She likes melons, %s, and she remembers who brings them. Don't park her on anything you're fond of." },
        { 402265, 25000000, 900324, 150, "Trader's Gilded Brutosaur", "Sold! Tilly keeps the keys, %s, and Gizzy keeps the books. Her mother and father think she's still on GM Island." },
    };

    bool Unlocked(Player* player, uint32 product)
    {
        return product == CARAVAN || (product == GILDED && player->GetPlayerSetting(SETTING, 0).IsEnabled());
    }

    void Whisper(Player* player, Creature* creature, std::string const& text)
    {
        creature->Whisper(text, LANG_UNIVERSAL, player);
    }

    // Sends the numbers the text shows and says which of the three texts from first on shows them.
    uint32 PrepareText(Player* player, uint32 first)
    {
        uint32 thousands = uint32(Notes::HeldGold(player) / 1000);
        if (!thousands)
            return first;
        if (thousands < 1000)
        {
            player->SendUpdateWorldState(STATE_HEAD, thousands);
            return first + 1;
        }
        player->SendUpdateWorldState(STATE_HEAD, thousands / 1000);
        player->SendUpdateWorldState(STATE_HEAD + 1, thousands / 100 % 10);
        player->SendUpdateWorldState(STATE_HEAD + 2, thousands / 10 % 10);
        player->SendUpdateWorldState(STATE_HEAD + 3, thousands % 10);
        return first + 2;
    }

    void ShowPage(Player* player, Creature* creature, uint32 product)
    {
        Product const& info = PRODUCT[product];
        std::string price = Notes::Commas(info.priceGold) + " gold";
        uint32 text = PrepareText(player, info.text);
        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GOSSIP_ICON_MONEY_BAG, "I'll take it: " + price + ", in Steamwheedle Doubloons only.", SENDER_BUY, product, "Pay " + price + " in Steamwheedle Doubloons for the " + info.name + "? Meezlo takes doubloons from your bags, never gold from your purse. No refunds. It needs a Riding skill of " + std::to_string(info.riding) + ", and it can be traded until someone learns it.", 0, false);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Back", SENDER_BACK, 0);
        SendGossipMenuFor(player, text, creature->GetGUID());
    }

    void ShowRumors(Player* player, Creature* creature)
    {
        player->PrepareGossipMenu(creature, MENU_RUMORS);
        if (Unlocked(player, GILDED))
            AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Is there anything grander than the caravan?", SENDER_SHOW, GILDED);
        player->SendPreparedGossip(creature);
    }

    // Whether the options of type "gossip" on the page the player sees all lead to the rumors page. The core does not say which option was chosen, only its type.
    bool LeadsToRumors(Player* player)
    {
        GossipMenu const& menu = player->PlayerTalkClass->GetGossipMenu();
        bool leads = false;
        for (auto const& [id, item] : menu.GetMenuItems())
        {
            if (item.Sender || item.OptionType != GOSSIP_OPTION_GOSSIP)
                continue;
            GossipMenuItemData const* data = menu.GetItemData(id);
            if (!data || data->GossipActionMenuId != MENU_RUMORS)
                return false;
            leads = true;
        }
        return leads;
    }

    void Buy(Player* player, Creature* creature, uint32 product)
    {
        Product const& info = PRODUCT[product];
        uint64 missing = 0;
        switch (Notes::CanSpend(player, info.priceGold, 1, missing))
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
        if (InventoryResult msg = player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, info.mount, 1); msg != EQUIP_ERR_OK)
        {
            player->SendEquipError(msg, nullptr, nullptr, info.mount);
            return;
        }
        Item* item = player->StoreNewItem(dest, info.mount, true);
        if (!item)
            return;

        std::string taken, change;
        if (!Notes::Spend(player, info.priceGold, taken, change))
        {
            // Cannot happen after CanSpend; never leave a free one behind.
            player->DestroyItem(item->GetBagSlot(), item->GetSlot(), true);
            LOG_ERROR("module", "mod-tofu-exchange: {} ({}): brutosaur payment failed, nothing sold.", player->GetName(), player->GetGUID().GetCounter());
            return;
        }
        player->SendNewItem(item, 1, true, false);

        // The coins, the mount, and the record of the purchase are saved together, so a crash cannot keep one and lose the others.
        CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
        player->SaveInventoryAndGoldToDB(trans);
        if (product == CARAVAN)
        {
            player->UpdatePlayerSetting(SETTING, 0, 1);
            trans->Append(PlayerSettingsStore::PrepareReplaceStatement(player->GetGUID().GetCounter(), SETTING, { PlayerSetting(1) }));
        }
        CharacterDatabase.CommitTransaction(trans);

        std::string sold = info.sold;
        sold.replace(sold.find("%s"), 2, player->GetName());
        Whisper(player, creature, sold + (change.empty() ? "" : " And your change: " + change + "."));
        LOG_INFO("module", "mod-tofu-exchange: {} ({}): bought the {} for {}, change {}.", player->GetName(), player->GetGUID().GetCounter(), info.name, taken, change.empty() ? "none" : change);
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

        using namespace Brutosaur;
        if (sender == SENDER_BUY || sender == SENDER_SHOW)
        {
            if (action > GILDED || !Unlocked(player, action))
                return false;
            if (sender == SENDER_BUY)
                Buy(player, creature, action);
            ShowPage(player, creature, action);
            return true;
        }
        // The core gives an option from the database sender 0 and its OptionType as the action.
        if (sender == SENDER_BACK || (!sender && action == GOSSIP_OPTION_GOSSIP && LeadsToRumors(player)))
        {
            ShowRumors(player, creature);
            return true;
        }
        if (!sender && action == GOSSIP_OPTION_SPIRITGUIDE)
        {
            ShowPage(player, creature, CARAVAN);
            return true;
        }
        return false;
    }
};

void AddSC_tofu_exchange_brutosaur()
{
    new TofuExchangeBrutosaurSeller();
}
