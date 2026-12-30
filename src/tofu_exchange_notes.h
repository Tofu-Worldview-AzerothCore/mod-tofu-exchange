/*
 * mod-tofu-exchange: the Coinwhistle Mint, the Steamwheedle Doubloons sold by Gizzlo Coinwhistle (internal name Notes).
 *
 * The broker's gossip script (tofu_exchange.cpp) calls AddHubOption on its first page and passes every select whose sender is in [SENDER_FIRST, SENDER_LAST] to OnSelect.
 */

#ifndef TOFU_EXCHANGE_NOTES_H
#define TOFU_EXCHANGE_NOTES_H

#include "Define.h"

#include <string>

class Creature;
class Player;

namespace TofuExchange::Notes
{
    constexpr uint32 SENDER_FIRST = 60;
    constexpr uint32 SENDER_LAST = 69;

    // Adds "Coinwhistle Mint" to the current gossip menu when TofuExchange.Enable and TofuExchange.Notes.Enable are on.
    void AddHubOption(Player* player);

    // Handles a Coinwhistle Mint select. Returns false when the caller should show its own first page (the page's Back option, the service being off, or a sender outside the range).
    bool OnSelect(Player* player, Creature* creature, uint32 sender, uint32 action);

    // True for a Steamwheedle Doubloon (items 900149 to 900153).
    bool IsNote(uint32 entry);

    // Whether the Mint sells doubloons now (TofuExchange.Enable and TofuExchange.Notes.Enable).
    bool Enabled();

    // Gold worth of the doubloons in the backpack and ordinary bags; the bank is not read.
    uint64 HeldGold(Player* player);

    enum class Payment { OK, SHORT, NO_SPACE };

    // What Spend would answer, without taking anything. slots: empty bag slots the caller needs besides those of the change. missing: gold short, or slots short.
    Payment CanSpend(Player* player, uint32 gold, uint32 slots, uint64& missing);

    // Takes doubloons worth gold (a multiple of 1,000) from the bags, the largest first, and gives change in doubloons. Takes nothing unless CanSpend says OK. taken, change: what moved, in words (change is empty for none).
    bool Spend(Player* player, uint32 gold, std::string& taken, std::string& change);

    // 4925000 as "4,925,000".
    std::string Commas(uint64 value);
}

void AddSC_tofu_exchange_notes();

#endif
