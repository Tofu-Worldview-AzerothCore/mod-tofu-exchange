/*
 * mod-tofu-exchange: the token buyer, Pennik Coinwhistle <Token Buyer> (creature 900197, ScriptName npc_tofu_token_buyer), on GM Island.
 *
 * He pays gold for the currencies of the Journal's Currencies tab (TOKENS): Honor and Arena Points, emblems, marks, shards, seals, and tokens. Rates are in copper per unit, times TofuExchange.Tokens.RateMultiplier. Honor sells in lots of 1,000 points and Arena Points in lots of 100; everything else sells one by one.
 * The page lists only what the character holds (bags and currency tab, never the bank), one option per currency with a confirm box. Confirming sells the amount the option showed; when the character no longer holds that much, nothing is sold and the page is shown again.
 * The gold is paid with Player::ModifyMoney, so an open Blackwater loan takes it first. A sale that would not fit under the gold cap is refused before anything is taken. There is no buyback.
 * Off unless TofuExchange.Enable and TofuExchange.Tokens.Enable are 1. Headless sessions (random bots, addclass bots, and altbots) get no options and cannot sell.
 */

#include "tofu_exchange_notes.h"

#include "Chat.h"
#include "Config.h"
#include "Creature.h"
#include "CreatureScript.h"
#include "GossipDef.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedGossip.h"
#include "WorldScript.h"
#include "WorldSession.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <string>
#include <vector>

namespace TofuExchange::Tokens
{
    constexpr uint32 TEXT_GREETING = 900404;
    constexpr uint32 TEXT_WHY = 900405;

    constexpr uint32 SENDER_PAGE = 1;                  // the list of what the character holds
    constexpr uint32 SENDER_SELL = 2;                  // action = token index + units * TOKEN_BITS
    constexpr uint32 SENDER_WHY = 3;

    constexpr uint32 TOKEN_BITS = 64;

    constexpr uint32 HONOR = 0;                        // stands for Honor Points in Token::item
    constexpr uint32 ARENA = 1;                        // stands for Arena Points in Token::item

    struct Token
    {
        uint32 item;
        uint32 rate;                                   // copper per unit
        uint32 lot;
    };

    // Listed in this order. The client shows at most 32 options: keep at most 31 rows, since the why option needs one.
    constexpr Token TOKENS[] =
    {
        { 49426, 2400, 1 },                            // Emblem of Frost
        { 47241, 1200, 1 },                            // Emblem of Triumph
        { 45624, 720, 1 },                             // Emblem of Conquest
        { 40753, 480, 1 },                             // Emblem of Valor
        { 40752, 360, 1 },                             // Emblem of Heroism
        { 29434, 300, 1 },                             // Badge of Justice
        { HONOR, 3, 1000 },
        { ARENA, 30, 100 },
        { 20558, 300, 1 },                             // Warsong Gulch Mark of Honor
        { 20559, 300, 1 },                             // Arathi Basin Mark of Honor
        { 20560, 300, 1 },                             // Alterac Valley Mark of Honor
        { 29024, 300, 1 },                             // Eye of the Storm Mark of Honor
        { 42425, 300, 1 },                             // Strand of the Ancients Mark of Honor
        { 47395, 300, 1 },                             // Isle of Conquest Mark of Honor
        { 43589, 300, 1 },                             // Wintergrasp Mark of Honor
        { 43228, 120, 1 },                             // Stone Keeper's Shard
        { 37836, 300, 1 },                             // Venture Coin
        { 44990, 625, 1 },                             // Champion's Seal
        { 41596, 3750, 1 },                            // Dalaran Jewelcrafter's Token
        { 43016, 1250, 1 },                            // Dalaran Cooking Award
        { 24579, 600, 1 },                             // Mark of Honor Hold
        { 24581, 600, 1 },                             // Mark of Thrallmar
        { 26045, 300, 1 },                             // Halaa Battle Token
        { 26044, 300, 1 },                             // Halaa Research Token
        { 28558, 300, 1 },                             // Spirit Shard
    };

    constexpr uint32 COUNT = uint32(std::size(TOKENS));
    static_assert(COUNT < GOSSIP_MAX_MENU_ITEMS && COUNT <= TOKEN_BITS, "one option per token and the why option must fit the menu");

    std::atomic<bool> sEnabled{ false };
    std::atomic<float> sMultiplier{ 1.0f };

    // Units the character can sell now: what it holds, cut down to whole lots.
    uint32 Sellable(Player* player, Token const& token)
    {
        uint32 held = token.item == HONOR ? player->GetHonorPoints() : token.item == ARENA ? player->GetArenaPoints() : player->GetItemCount(token.item, false);
        return held - held % token.lot;
    }

    uint64 Price(Token const& token, uint32 units)
    {
        return uint64(double(units) * double(token.rate) * double(sMultiplier.load()) + 0.001);
    }

    std::string Name(Token const& token)
    {
        if (token.item == HONOR)
            return "Honor Points";
        if (token.item == ARENA)
            return "Arena Points";
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(token.item);
        return proto ? proto->Name1 : std::string("Unknown token");
    }

    // 28850000 copper as "2,885g"; 288 as "2s 88c".
    std::string Money(uint64 copper)
    {
        std::string out;
        auto add = [&out](uint64 value, char const* unit)
        {
            if (!value)
                return;
            if (!out.empty())
                out += " ";
            out += TofuExchange::Notes::Commas(value) + unit;
        };
        add(copper / 10000, "g");
        add(copper / 100 % 100, "s");
        add(copper % 100, "c");
        return out.empty() ? std::string("0c") : out;
    }

    void Whisper(Player* player, Creature* creature, std::string const& text)
    {
        creature->Whisper(text, LANG_UNIVERSAL, player);
    }

    void ShowPage(Player* player, Creature* creature)
    {
        ClearGossipMenuFor(player);
        if (sEnabled.load() && !player->GetSession()->IsHeadless())
            for (uint32 i = 0; i < COUNT; ++i)
            {
                Token const& token = TOKENS[i];
                uint32 units = Sellable(player, token);
                if (!units || !Price(token, units))
                    continue;
                std::string amount = TofuExchange::Notes::Commas(units);
                std::string pay = Money(Price(token, units));
                std::string popup = "Sell " + amount + " x " + Name(token) + " for " + pay + "? There is no buying them back.";
                AddGossipItemFor(player, GOSSIP_ICON_MONEY_BAG, Name(token) + " (" + amount + "): " + pay, SENDER_SELL, i + units * TOKEN_BITS, popup, 0, false);
            }
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Why do you want these?", SENDER_WHY, 0);
        SendGossipMenuFor(player, TEXT_GREETING, creature);
    }

    void ShowWhy(Player* player, Creature* creature)
    {
        ClearGossipMenuFor(player);
        AddGossipItemFor(player, GOSSIP_ICON_CHAT, "Back", SENDER_PAGE, 0);
        SendGossipMenuFor(player, TEXT_WHY, creature);
    }

    void Sell(Player* player, Creature* creature, uint32 index, uint32 units)
    {
        if (!sEnabled.load() || player->GetSession()->IsHeadless() || index >= COUNT || !units)
            return;
        Token const& token = TOKENS[index];
        if (units % token.lot || units > Sellable(player, token))
        {
            Whisper(player, creature, "That pile changed while we were talking. Have another look.");
            return;
        }
        uint64 pay = Price(token, units);
        if (!pay)
            return;
        // Checked before anything is taken; ModifyMoney refuses a sum that reaches the cap.
        if (uint64(player->GetMoney()) + pay >= uint64(MAX_MONEY_AMOUNT))
        {
            Whisper(player, creature, "Your purse can't hold that much. Spend some, or buy doubloons from Gizzlo, then come back.");
            return;
        }
        if (!player->ModifyMoney(int32(pay)))
            return;
        if (token.item == HONOR)
            player->ModifyHonorPoints(-int32(units));
        else if (token.item == ARENA)
            player->ModifyArenaPoints(-int32(units));
        else
            player->DestroyItemCount(token.item, units, true);
        std::string line = "Sold " + TofuExchange::Notes::Commas(units) + " x " + Name(token) + " for " + Money(pay) + ".";
        ChatHandler(player->GetSession()).SendSysMessage(line);
        LOG_INFO("module", "mod-tofu-exchange: {} ({}): token buyer: {}", player->GetName(), player->GetGUID().GetCounter(), line);
    }

    void LoadConf()
    {
        bool exchange = sConfigMgr->GetOption<bool>("TofuExchange.Enable", false);
        bool tokens = sConfigMgr->GetOption<bool>("TofuExchange.Tokens.Enable", false);
        float multiplier = sConfigMgr->GetOption<float>("TofuExchange.Tokens.RateMultiplier", 1.0f);
        if (!(multiplier >= 0.0f && multiplier <= 100.0f))
        {
            LOG_ERROR("module", "mod-tofu-exchange: TofuExchange.Tokens.RateMultiplier is {} (must be 0 to 100); using 1.", multiplier);
            multiplier = 1.0f;
        }
        sMultiplier = multiplier;
        sEnabled = exchange && tokens;
        LOG_INFO("module", "mod-tofu-exchange: token buyer {}.", sEnabled.load() ? "enabled" : "disabled");
    }
}

class npc_tofu_token_buyer : public CreatureScript
{
public:
    npc_tofu_token_buyer() : CreatureScript("npc_tofu_token_buyer") { }

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        TofuExchange::Tokens::ShowPage(player, creature);
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 sender, uint32 action) override
    {
        using namespace TofuExchange::Tokens;
        switch (sender)
        {
            case SENDER_SELL:
                Sell(player, creature, action % TOKEN_BITS, action / TOKEN_BITS);
                ShowPage(player, creature);
                break;
            case SENDER_WHY:
                ShowWhy(player, creature);
                break;
            default:
                ShowPage(player, creature);
                break;
        }
        return true;
    }
};

class TofuExchangeTokensWorld : public WorldScript
{
public:
    TofuExchangeTokensWorld() : WorldScript("TofuExchangeTokensWorld", { WORLDHOOK_ON_AFTER_CONFIG_LOAD }) { }

    void OnAfterConfigLoad(bool /*reload*/) override
    {
        TofuExchange::Tokens::LoadConf();
    }
};

void AddSC_tofu_exchange_tokens()
{
    new npc_tofu_token_buyer();
    new TofuExchangeTokensWorld();
}
