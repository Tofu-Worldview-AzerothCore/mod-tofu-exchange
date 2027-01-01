-- Reverts tofu_exchange_2027_01_01_00_token_buyer: removes Pennik Coinwhistle, his spawn, and his texts.
DELETE FROM `creature` WHERE `guid` = 7000310;
DELETE FROM `npc_text` WHERE `ID` BETWEEN 900404 AND 900405;
DELETE FROM `creature_template_model` WHERE `CreatureID` = 900197;
DELETE FROM `creature_template` WHERE `entry` = 900197;
