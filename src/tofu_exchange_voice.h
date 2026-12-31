/*
 * mod-tofu-exchange: the two brokers of Coinwhistle Financial Services and what each of them says.
 *
 * Gizzlo Coinwhistle (creature 900080) stands on GM Island. His daughter Gizzy (creature 900150) rides on the Trader's Gilded Brutosaur and runs the same services on the same ledgers: one loan, one membership, and one set of bonds per character, whoever sells them. Only the words differ. Every page and whisper of a service goes through this file: Text picks the npc_text of a page, Pick the whisper.
 * Letters, the collection of a loan, and system messages always come from Gizzlo.
 */

#ifndef TOFU_EXCHANGE_VOICE_H
#define TOFU_EXCHANGE_VOICE_H

#include "Creature.h"
#include "Define.h"

#include <utility>

namespace TofuExchange::Voice
{
    constexpr uint32 NPC_GIZZLO = 900080;
    constexpr uint32 NPC_GIZZY = 900150;

    // npc_text of a page at Gizzlo, and of the same page at Gizzy (data/sql/db-world/updates/tofu_exchange_2026_12_31_00_gilded_brutosaur.sql).
    constexpr std::pair<uint32, uint32> TEXTS[] =
    {
        { 900076, 900327 },                            // the hub
        { 900071, 900328 },                            // Azeroth Bond Exchange
        { 900072, 900329 },                            // Kirin Tor
        { 900073, 900330 },                            // Steamwheedle
        { 900074, 900331 },                            // Venture Co.
        { 900075, 900332 },                            // closed
        { 900077, 900333 },                            // Repair Rebate Club
        { 900081, 900334 },                            // Coinwhistle Spirit Express
        { 900079, 900335 },                            // Blackwater Lending
        { 900086, 900336 },                            // Coinwhistle Mint
    };

    inline bool IsBroker(uint32 entry) { return entry == NPC_GIZZLO || entry == NPC_GIZZY; }

    inline bool IsGizzy(Creature const* creature) { return creature && creature->GetEntry() == NPC_GIZZY; }

    inline uint32 Text(Creature const* creature, uint32 text)
    {
        if (IsGizzy(creature))
            for (auto const& [gizzlo, gizzy] : TEXTS)
                if (gizzlo == text)
                    return gizzy;
        return text;
    }

    inline char const* Pick(Creature const* creature, char const* gizzlo, char const* gizzy) { return IsGizzy(creature) ? gizzy : gizzlo; }
}

#endif
