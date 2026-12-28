p3x: g_frontEndRequest 0x463C78 and g_profileCopyA / B are one object each; census of the parts that still stand alone (Opus, 2026-12-26)
=========================================================================================================================================

RESULT
- g_frontEndRequest is ONE typed object, CFrontEndRequest (0x3A0 bytes, new include/frontend/frontendrequest.h, size checked). 20 globals inside it (g_fe_463C98, CE5, CE6, CE8, CE9,
  D48..D4F, D50..D52, D57, g_fe_464015) and the second view struct CLoadScreenBlock are gone. No IN_OBJECT macro was needed.
- g_profileCopyA is a CB3ProfileCalculatedData, g_profileCopyB an SProfileUnlocks. The nine globals inside B (g_goalDoneCopy, g_44D50F, D558, D5E0, D5EA, D5F4, D608, D612, D617) are gone.
- Harness: whole tree 4,253 of 4,254 with these files in place (build/agent_p3x/prog1.log, 10:20), 0 lost against the baseline; all 18 touched TUs 0 in tuscore --cmp.
- Relink on ltcgfull_i30 (p3x_2, 27 objects): printed 4,255 -> 4,244. Gained 0xF31E0, lost 12. Read these numbers with care:
    10 of the 12 (0x1BDD50 in online_007, nine in online_008) are NOT real: another batch renamed those functions in src/ while the snapshot's objects still have the old names, so the scorer
    cannot pair them. I replaced neither object. Not proved by a link: a relink after that batch lands should show them again.
    2 are real: 0x5C380 (6) and 0x5F4A0. Both are on the list of known symbol-pad ties; padscan says 6 at 42 of 64 pads and 2 at 62 of 64. So "0 lost" is NOT reached strictly: 4,254 real.

va       | harness / link before -> after | status | note
0x303D0  | 0 / 0 -> 0 / 0   | MATCH | tie, bad at 19 of 64 pads -> 1 of 64: `model` set before the counter (radialblur.cpp). It had turned in my first relink
0xF31E0  | 0 / 8 -> 0 / 0   | MATCH, also in the link now | tie, bad at 11 of 64 pads -> 6 (fe3d.cpp). Can still turn
0x5C380  | 0 / 0 -> 0 / 6   | MATCH in the harness | tie; game_010.cpp belongs to o1x, not touched
0x5F4A0  | 0 / 0 -> 0 / 2   | MATCH in the harness | tie; o4x: settle it last
0x61B20 0x61BF0 0x61E40 0x61FC0 0x62470 0x61370 0x615D0 0x617D0 0x610D0 0xE6F60 0xE7640 0x2A720 0x1B5C0 and the rest of the 18 TUs | 0 -> 0 | MATCH | typed members

NOT MINE, BUT YOU WILL SEE IT: the last whole-tree run (10:49) says 4,249. 0x5F0A0, 0x5F4A0, 0x5FD30 (eventrecords.cpp) went to 2 and 0xBA6A0 (C_vt_003AB4F0.cpp) to 6 after other batches
changed shared headers (component.h 10:45, screenmgr.h 10:44, screenclasses.h). My headers date from before the 10:20 run, where all four matched. padscan: 0x5F0A0 bad at 4 of 8 pads tried, 0x5FD30 6 of 8, 0xBA6A0 4 of 8.
0x5C380 is 6 in that run too: game_010.cpp and its driver are being edited by another batch. build/progress.json also has no row any more for 0x43EC0 (shadow.cpp) and 12 eaonline functions that other batches renamed or moved.

EVIDENCE FOR THE EXTENTS (game code)
- 0x463C78..0x464018: ResetFrontEndRequest 0x61B20 (request in EAX) writes +0x00..+0x24, +0x72, +0xC4..+0xE2, +0x398, +0x39C through one pointer; 0x61BF0 clears +0x39D and writes +0x28..+0x80 and
  the arrays at +0x35C and +0x368; 0x61E40 (ESI) +0x6F and +0xD0..+0xD9; 0x61FC0 gets &g_frontEndRequest. The next object, g_carSlots, starts at 0x464018.
- 0x44D240 / 0x44D4B8: ResetProfile 0x1B5C0 copies 0x9E dwords (0x278 bytes), then 0x58 dwords and a word (0x162 bytes).

BEHAVIOUR (only in a link of our own, the harness could not show it)
- The copy of the profile's unlock flags now reaches the flags RefreshMenuLists 0x62470 compares with: before, it compared with nine tables nobody filled, so everything already unlocked looked new.
- The reset and the results code now reach the bytes the flow states and CB3PostEventComponent read (online, grand prix, two players, crash party, teams, awards shown).
Not tried in a running build.

CENSUS: definitions in src/ whose game address lies inside another defined object (reported, NOT fixed)
No existing tool gives it. aliasscan.py --class member-of-container compares names at ONE address; addrcheck.py compares operands with our own declarations, so it agrees with a split;
datadefs.py container_extents knows only objects of the .CRT$XCU segments, up to the hull's end.
Method: build/agent_p3x/census.py LINKDIR (object names from a finished link's map; constants and pointers followed through registers, stack arguments and 4 levels of calls; ~30 s) and
readonly.py. All 187 rows with functions: build/agent_p3x/census.tsv. After this batch: 187 pairs, 30 containers; the pairs overlap (a part inside two nested containers counts twice).
"Read only" = the game never writes the part by its own address, so every write goes through the container: with two objects our readers see the start value. Fix those first.

REAL
container               | extent seen          | by (caller -> function at instruction)      | parts | read only / parts named
g_graphicsManager 4D6170| ..4D6B38             | 0x1AE340 -> 0x40500 at 0x405D0; 0x15A60 -> 0x3C8A0 | 32 | 17: g_font, g_fontTitle, g_fontSmall, g_screenWidth, g_screenHeight, g_safeAreaLeft/Right/Top, g_netClock32,
                        |                      |                                             |       |   g_rsDefault93, g_trafficDrawOn, g_feViewPasses, g_hudWideBar, g_fe_4D617E, g_4D61D4, g_gm4D64D8, g_shapeParticleVS
g_statusTable 3F9CC0    | ..3FA6B8             | 0x15A60 -> V00 0x22F60 writes +0x04..+0x9F4 | 44    | 10: g_textBankSize, g_headBankSize, g_btvSizeA/B, g_musicBuffer/Owner/Size, g_audioBufA/B/C (all resource locks)
g_feFade 557880         | ..559280             | 0x15F10 -> 0x63590 at 0x63656 (rep stosd)   | 31    | 3: g_feFadeColour1, g_feFadeColour3, g_feSprites557A50. Our definitions happen to lie in the game's order
g_soundMgr 40B310       | ..411E75             | 0x15F10 -> 0x135040 at 0x1357C5             | 13    | 0: g_vehicleAudioMgr (+0x2E10), ten s_* fade / pitch tables of audio_018.cpp, g_sfx411BE4_, g_sfx411C15_
g_vehicleAudioMgr 40E120| ..411E5E             | 0x1AA990 -> 0x13F1D0 at 0x13F2AC            | 12    | the same ten and two; it lies in g_soundMgr itself
g_saveJob 44CAA8        | ..44CB20             | 0x15A60 -> Setup 0x21C20 at 0x21CC2         | 2     | 1: g_saveSpaceNeeded (+0x6C); g_saveSpaceFree (+0x70)
g_app 4A4B90            | ..4A7199             | 0x15A60 -> 0x13EB0 at 0x13EF8               | 2     | 2: g_4A52B2 (+0x722), g_app25F4 (+0x25F4)
g_lobbyPlayInfo 49F550  | ..49FA30             | 0x1B9210 -> 0x216810 at 0x216830 (rep stosd, 0x4E0 bytes) | 4 | 2: g_rankWhen, g_rankNumPlayers; g_rankAuth, g_rankPlayers
g_vehicleTuning 478A50  | ..479534             | 0x104C70 -> 0x11A8B0 at 0x11A8DB (+0xAE0)   | 1     | g_cullTotals, only zeroed by its own address; the readers go through the container
g_effectsManager 5A9A00 | ..60DF88             | 0x1AA720 -> 0x17F290 at 0x17F2E0            | 11    | 1: g_fxEpoch; g_5B93A4, 5C74F4, 5D5644, 5E3794, 5E38BC, 5E39AC, 5E3A9C, 5E3B8C, 5E3C7C, 5E3D6C (only written by 0x1AA990)
g_netSession 572980     | ..57BD00 and beyond  | 0x27DE0 -> 0xFCE80 at 0xFCD12               | 2     | g_netComms, g_xnetLink: still stand-in objects for one file each (config/inobject_keep.txt)
g_game 4A71A0           | ..4D5374             | 0x101E10 -> 0x17310                         | 2     | g_eventDb4D1FE8_ (read only), g_textBank: inobject_keep.txt
g_carSlots 464018       | ..464722             | 0x15A60 -> 0x62B40 at 0x62BC4               | 2     | g_feFlagBoxTexture (read only), g_feArrowTexture: inobject_keep.txt
g_widgetMgr 54FF30      | ..557580             | 0x63050 -> 0x60570 at 0x60D63               | 2     | g_fe5501F4_, g_fe550886_ (read only): inobject_keep.txt
race state from 64B310  | ..734FB0             | 0x125A50 -> 0x111340 at 0x11134E            | 3     | g_fxContactCount (read only), g_slotCars, g_localSlotA: inobject_keep.txt. The table shows them under g_snapshot 0x64B288
g_rsQueuedTab 75DB80    | ..75DE18             | 0x1D7180 at 0x1D7196 (rep stosd)            | 1     | g_rsQueued = [0x42]
g_rsValueTab 75D4A0     | ..75D738             | 0x1D7180 at 0x1D71BA (rep movsd)            | 1     | g_rsValue = [0x42]
g_blendWaves 3F7140     | our own type, 8 x 0x18| 0x15B750 -> 0x15BC50 reads elements 2 and 6 by pointer | 2 | 2: g_blendFrom1 = [2].m_duration, g_blendFrom3 = [6].m_duration. Constants, so no wrong value today

ARGUABLE
g_raceKfsLoad 47A0D0    | our own type (0x48)  | no access through a pointer to these places | 6     | g_47A0D4, 47A100, g_flow47A104, 47A105, 47A10C, 47A110: absolute writes in race_003. Our sizeof says one object
g_aiTuning 47A140       | our own type (0x180) | none                                        | 1     | g_trailMemory 0x47A270: m_rest is probably 0x50 bytes too long (the header says "size unknown")
g_feBoardTexts             | our own array (0xC4E)| none                                        | 1     | g_fe_4682E8: the array [9][5][35] is probably [8][4][35] (0x8C0 bytes = the distance)
g_feBoardRecords             | our own array (0xE10)| none                                        | 1     | g_fe_56D250: the same, [8][4] (0xA00 bytes = the distance)
g_fe_56FD98             | our own int[4]       | 0x50A70 passes 0x56FDA0 alone               | 1     | g_uvBottomRight: two CVec2 one behind the other, read as one array by C_vt_003AB4F0.cpp
g_fxFireSys 60E200      | ..60E2F8             | 0x181780 -> 0x189D50 at 0x189D6E            | 1     | g_fxRng (+0xF0): the pointer is stepped in the caller; may be two neighbours
g_app (+0x2609)         | our own type         | none reaches the byte                       | 1     | g_app2609, only written (0x15F10)
Rows inside g_statusTable, g_graphicsManager, g_feFade or audio_018's tables that start at one of their parts are repeats of the rows above.

Two rows are worse than a wrong value, because the code writes behind our object:
- g_saveJob: class CSaveJob ends at +0x6C, CSaveJob::Setup writes +0x6C..+0x74 through SSaveJobTail (profiles.cpp:105), so in a link of ours it writes into the next object, and the save prompts read 0 blocks needed.
- g_lobbyPlayInfo is char[292], LobbyApiSetPlayInfo 0x216810 clears 0x4E0 bytes.
What the census cannot see: containers without a definition or a known address, parts whose address no name, comment or symbols.csv row gives, pointers read back from memory.

NEW RULES (docs/research/ltcg-matching.md "p3x", one line in docs/RULES.md)
1. A global the game only reads by its own address is a part of a bigger object.
2. A tie between two locals: the number of bad pads is the distance between their first uses; exchange them.
3. An #include in a shared header turns ties in files nobody touched.

SPLIT CORRECTIONS: none.

MERGE ITEMS
- config/symbols.csv, names that are members now (I did not edit the file): 0x00463CE8, 0x00463CE9, 0x00463D4C, 0x00463D52, 0x00464015, 0x0044D4FB, 0x0044D50F, 0x0044D558, 0x0044D5E0, 0x0044D5EA, 0x0044D5F4, 0x0044D608,
  0x0044D612, 0x0044D617. 0x00463C90, 94, 9C and 0x00463D3C, D40: member names changed. Notes at 0x61420, 0x617D0, 0x61930 still say CLoadScreenBlock.
- config/undefdata_hints.csv:32 (g_44D617) is stale.
- build/agent_p3x/census.py is worth a place in tools/ (it needs a docstring for the address arguments and a test); I left it in build/.
- Next containers by effect: g_saveJob and g_app (small), then g_graphicsManager, g_statusTable, g_feFade.

PROPOSED symbols.csv ROWS: none (no new address).

CHECKS
Done: progress.py whole tree twice; tuscore --cmp on 18 TUs; padscan on 8 TUs; relinks; argroles 0 rows; switchcheck SAME 119; xcuvals --operands 3 rows, all in C_vt_003AC154.cpp (string padding, not touched);
annbind; addrcheck on p3x_2: no row on the new objects (1 WRONG-MEMBER 0x51C70, 1 SPLIT 0xD8530, 1 LITERAL 0xFB900, all in files I did not touch, not looked into); gate.py p3x 0 errors.
Not done: difftest, PC build, emulator.
RELINKS: TWO INSTEAD OF ONE. p3x_1 on ltcgfull_i29 (4,250; it left out game_010 and render_001 as asked) ran before the message about ltcgfull_i30; p3x_2 is on i30.

FILES
new: include/frontend/frontendrequest.h
include: frontend/loadscreen.h, frontend/screens_026.h, frontend/flowscreens.h, profile/calculateddata.h
src: app/feloadtask, frontend/loadscreen, frontend/flow/{flow_003, flow_006, flow_018, C_vt_003AC150, C_vt_003AC1E8}, frontend/screens/{screens_017, screens_026, C_vt_003ABE6C, C_vt_003ABEE4, awarddebug},
  frontend/widgets/{C_vt_003AB4B0, C_vt_003AB500}, frontend/render/fe3d, game/savegame, gamemodes/gamemodes_013, profile/{profile_001, profile_002}, render/radialblur
harness: app/feloadtask.drv, frontend/loadscreen.drv, frontend/flow/{flow_003, flow_006, flow_018, C_vt_003AC150}.drv, frontend/screens/{C_vt_003ABE6C, C_vt_003ABEE4, screens_017, screens_026}.drv, awarddebug.goal,
  frontend/widgets/C_vt_003AB500.{drv, e59}, profile/{profile_001, profile_002}.drv, game/savegame.drv
config/harness_objects.csv, tools/membername.py (five objects in its table), docs/research/ltcg-matching.md, docs/RULES.md
