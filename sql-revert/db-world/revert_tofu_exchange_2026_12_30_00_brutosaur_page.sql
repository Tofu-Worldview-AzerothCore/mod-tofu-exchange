-- Reverts tofu_exchange_2026_12_30_00_brutosaur_page.sql (acore_world). Meezlo's option for it is taken out in the internal repo's tools/coinwhistle-boxes/generate.py.
DELETE FROM `npc_text` WHERE `ID` BETWEEN 900318 AND 900321;
