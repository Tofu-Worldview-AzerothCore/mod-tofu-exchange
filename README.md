# mod-tofu-exchange

Adds a goblin banker who sells playful financial products for gold.

<!-- screenshot: Gizzlo's Financial Services menu (docs/mod-tofu-exchange.png) -->

- Bonds that mature after 3, 15, or 31 real days and pay out, default, or fail at set odds.
- Weekly memberships that refund repairs or carry a dead character's ghost to its body.
- One loan per character, repaid from gold earned.
- Doubloons worth up to 100,000 gold, to hold more than the gold cap (about 214,748 gold).
- A token buyer who pays gold for Honor, Arena Points, emblems, marks, and other currency tokens (`.npc add` not needed: his spawn on GM Island is in the module SQL).
- Two mounts for 5,000,000 and 25,000,000 gold, paid in doubloons (needs mod-retail-collection and a seller NPC, not included). The second unlocks after the first and carries an auction house, a mailbox, a bank, a guild bank, and a second banker.

## Install

Clone into `modules/` of your AzerothCore source, re-run CMake, and rebuild. Copy `conf/tofu_exchange.conf.dist` to `tofu_exchange.conf` and turn on the features you want. Spawn the banker: `.npc add 900080`.

Requires client `Item.dbc` rows for the bond and doubloon items (not included). The addon in `addon/TofuWealth` shows guild members' wealth.

MIT License. Part of [Tofu Worldview](https://github.com/Tofu-Worldview-AzerothCore).
