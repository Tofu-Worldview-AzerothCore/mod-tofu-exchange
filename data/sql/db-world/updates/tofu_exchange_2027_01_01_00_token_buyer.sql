-- mod-tofu-exchange: Pennik Coinwhistle <Token Buyer>, creature 900197, who pays gold for every token currency on GM Island (src/tofu_exchange_tokens.cpp). Hand-written.
-- Changes: creature_template and model 900197 (male goblin, display 7216 of stock Vizzklick 6568; faction 35, gossip), its spawn 7000310 on GM Island (map 1), and npc_text 900404 (greeting) and 900405 (why he buys).
-- IDs: creature 900197, creature_guid 7000310, npc_text 900404 to 900405 (registry/ids.tsv of the internal repo, owner tofu-exchange).
-- Check: SELECT entry, name, subname, npcflag, ScriptName FROM acore_world.creature_template WHERE entry = 900197; -- expected 900197 Pennik Coinwhistle Token Buyer 1 npc_tofu_token_buyer
--        SELECT COUNT(*) FROM acore_world.creature WHERE guid = 7000310 AND id = 900197; -- expected 1
-- Revert: sql-revert/db-world/revert_tofu_exchange_2027_01_01_00_token_buyer.sql
-- Re-runnable: yes (DELETE then INSERT on these IDs only). Needs a restart; players relaunch through the Tofu launcher (clears Cache).

DELETE FROM `creature` WHERE `guid` = 7000310;
DELETE FROM `npc_text` WHERE `ID` BETWEEN 900404 AND 900405;
DELETE FROM `creature_template_model` WHERE `CreatureID` = 900197;
DELETE FROM `creature_template` WHERE `entry` = 900197;

INSERT INTO `creature_template` (`entry`, `name`, `subname`, `gossip_menu_id`, `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `BaseAttackTime`, `RangeAttackTime`, `unit_class`, `unit_flags`, `unit_flags2`, `type`, `flags_extra`, `ScriptName`) VALUES
(900197, 'Pennik Coinwhistle', 'Token Buyer', 0, 80, 80, 2, 35, 1, 1, 1.14286, 2000, 2000, 1, 0, 2048, 7, 2, 'npc_tofu_token_buyer');

INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`) VALUES
(900197, 0, 7216, 1, 1);

INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(7000310, 900197, 1, 0, 0, 1, 1, 0, 16230.887, 16277.626, 20.923727, 2.1682975, 300, 0, 0, 5342, 0, 0, 0, 0, 0, '', NULL, 0, 'Pennik Coinwhistle, GM Island');

INSERT INTO `npc_text` (`ID`, `text0_0`, `text0_1`, `BroadcastTextID0`, `lang0`, `Probability0`) VALUES
(900404, 'Got war trinkets weighing down your pockets, $n? Emblems, marks, shards, seals. I pay in real coin, today.', 'Got war trinkets weighing down your pockets, $n? Emblems, marks, shards, seals. I pay in real coin, today.', 0, 0, 1),
(900405, 'Wars end, friend. When this one does, nobody''s striking these again. My family buried gold on this island. Me? I''m burying tomorrow''s antiques.', 'Wars end, friend. When this one does, nobody''s striking these again. My family buried gold on this island. Me? I''m burying tomorrow''s antiques.', 0, 0, 1);
