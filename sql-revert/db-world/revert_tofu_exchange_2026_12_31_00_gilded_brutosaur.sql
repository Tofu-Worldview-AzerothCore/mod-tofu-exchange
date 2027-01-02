-- Reverts tofu_exchange_2026_12_31_00_gilded_brutosaur.sql (acore_world). Take the passengers out of mod-tofu-retail-collection's mod_retail_collection_caravan.sql first.
DELETE FROM `npc_text` WHERE `ID` BETWEEN 900324 AND 900337;
DELETE FROM `gameobject_template` WHERE `entry` = 900042;
DELETE FROM `creature_text` WHERE `CreatureID` IN (900149, 900150);
DELETE FROM `creature_template_model` WHERE `CreatureID` IN (900149, 900150, 900201);
DELETE FROM `creature_template` WHERE `entry` IN (900149, 900150, 900201);
