dp1: definitions of game data in the original's form, file and order
Start: finallink_i51own / ltcgfull_i51on, sources 18ceeaedb. Nothing committed. Table before: build/reports/dataplan_dp1_before.tsv

STATE
- Harness: 4254 of 4254 functions match, EA 433 of 433 (progress.py --no-map, incremental after every group; no full forced run).
- Whole program (tools/relink.py on ltcgfull_i51on, 45 files replaced, build/relink/dp1c): 4253 of 4257. The four that differ are known load-order ties of
  config/ties.csv: 0x5C380, 0x5F4A0, 0xB4B10, 0xBA6A0. See TIES below.
- NOT done: a full ltcgfull, a finallink, a SHA-1. dataplan.py needs a finished finallink, so the "after" counts of section 1 are derived, not measured.

1. dataplan.py on finallink_i51own (before)
block objects stay form move rename
K 406 339 66 1 0 | S 1809 1424 19 366 0 | P 787 493 6 288 0 | A 605 602 1 2 0 | B 235 228 3 4 0 | C 6 6 | L 5 5
D 175 96 1 21 57 | E 100 98 0 2 0 | F 30 29 1 0 0 | G 156 132 18 6 0 | H 3 3
(q29x: K 297/406, A 420/609, B 78/200, E 47/100, F 4/30, G 115/172, L 0/43: q31x-q37x had done most of it already.)
Rows handled here: 22 (A 2, B 7, E 2, F 1, G 9, K 1). Their places were checked in the relink's map (right block, right neighbours' files). If dataplan agrees:
K 340, A 604, B all, E all, F all, G 141. C and L had nothing open.

2. Changes (each keeps every match)
A  g_offlineEvents, g_onlineEvents 0x3EC978/9F8   game/eventrecords -> assets/assets_001 (a file of rows 411-415; which one is a guess)
A  C_vt_003AB5C8.cpp: four statics removed, they were copies of krSettingsExtentX, krPanelRise, krPanelX, krBoxY
B  g_barTipWidth + g_barHeight 0x409880 -> one CVec2 g_barTipSize(12.5, 14) (macros keep the two names)
B  g_satUnitAxes 0x40A5B0 removed: it is the file's own kXAxis/kYAxis/kZAxis
B  g_boxClipMin/Max 0x40A5E0 -> vehicle/C_vt_003B1108; g_gravity4 0x40A8A0 -> vehicle/vehicle_005
B  g_vecX/Y/Z 0x3F8110 = app_r006's header axes; g_vecUp 0x40A8C0 = vehicle_r370's (named kUpAxis there); four surplus objects gone
B  g_statusTable 0x3F9CC0 and functions 0x22EF0-0x23B00 -> gamemodes_r034.cpp (row 34; tools/filesplit.py), 8 functions match there
B  g_flareGhostUV 0x3FB9E0: 4 sets, not 8 (the last four were the next file's axes)
B  g_hudAnchors, g_hudSlideDirs 0x3FD410 -> hud_009; g_feRowColours 0x4054B0 earlier in its file; g_feGlowOffsets 0x408FE0 -> render_r332
B  debug models' vectors 0x415EC0-0x415EFF, 0x4A3ED0 -> fx_r477; 0x416010 -> fx_r479
B  constructor form for s_boostVerts/Tint/Glow (hud_003), s_flameColour (ai_018), s_glowVelA..F (corona); the four vectors 0x416160-0x41619F in front of the last
B  CSoundMgr is 0x6B70 bytes (was 0x6B68): closes two steps; which member needs it is unknown, written as a pad
E  g_fe_4A1D2B, g_fe_4A1D2C -> render/shadow
F  g_iconCycleRate 0x4A3624 is the y of CVec2 g_iconCycle(0, rate) at 0x4A3620
G  g_netSession 0x572980: real constructor CNetSession::CNetSession() = 0xFC3D0 (was Func_FC3D0 + a helper object); CXNetLink is a member at +0x92A8
G  g_game: empty constructor (the real one, 0x15790, stays ConstructRaceObj: 83 harness files define g_game)
G  g_fxFireSys 0x60E200: real spark members, -> world/world_001; SFeGrid g_feBoardGrid 0x56D810 (was char[32]); g_2dVerts and g_debugVertices (constructor)
G  g_flareQuad, g_flareVerts, g_flareSunVerts -> render/render_005
K  g_k3A2928 0x3A2928 -> ai/aituning

3. Objects at the game's distance to the one in front, and their bytes (build/agent_dp1/distcmp.py; ltcgfull_i51on -> relink dp1c)
K 279 (80,700) -> 280 (80,704)      S 1406 (28,813) -> 1406 (28,501)      P 458 (1,900) unchanged       A 582 (63,789) -> 589 (64,105)
B 208 (106,819) -> 230 (114,789)    C 5, L 4 unchanged                    D 29 (118,250) -> 30 (118,266)   E 87 (469) -> 90 (478)
F 17 (2,256) -> 18 (2,960)          G 72 (51,608) -> 77 (243,652), of which g_game 188,960                H 2 (20) -> 1 (12)
Sum of the bytes: 460,392 -> 661,135. Steps left: A 14 (was 20), B 1 (was 21), E 9 (11), F 10 (11), G 54, H 1.
What this does NOT mean: a distance is not an address. One step shifts everything behind it, so placerun.py still has to move almost all of the 433,784 bytes.
That number was not measured again; I expect a small change only.
Lost distances: three in S (vtable 0x3A98A0, vtable 0x3AB374, string 0x3AF608: the order there is the front end's memory and moves with any edit; three others were
gained), g_SlotMapping 0x3F7C48 (A, library), s_point 0x7547F0 (H, 4-byte rounding).

4. TIES
tools/tiepads.py auto on the last state (build/relink/dp1c): with the single pad 27@render/eatrax all 12 ties are right, "lost none" against the snapshot, and no start-up
function differs from the game's. So no function is lost. (Log: build/agent_dp1/ties3.log. After that link only comments and a final newline changed.)
The pads now in config/ltcgfull_pad.txt (6@app/feloadtask, 47@render/eatrax; untracked, not mine, not changed) are for the old sources.
Without new pads start-up function 0x2BF270 (assets_011) differs too.

5. Merge items for the coordinator
- port/platform/xcu.cpp:61 calls CNetSession::Func_FC3D0(), which is now the constructor: write `new (p) CNetSession` or `p->CNetSession::CNetSession()`. port/ was not
  touched, so the PC build will not compile until then. It is port/'s only use of a name changed here (searched, not built).
- vehicle_r370.cpp and app_r006.cpp give header axes external linkage. If a later tool looks for the static names `?kYAxis@@3UCConstVector@@B` of these two files
  (placerun, hdrlink), it will not find them. The relink had no complaint; the final link has to show it.
- new harness files: game/eventrecords.events.cpp, gamemodes/gamemodes_r034.* (5) and gamemodes/C_vt_003AAE48.gamemodes_r034_src.cpp
- config/xcuvals_ignore.txt has a row for g_netSession that may no longer be needed.
- config/symbols.csv: 6 file names and one name (0x000FC3D0) changed, no new addresses, so no rows proposed.

6. Tried and open
- Moving BoxContactTriangles 0x107950 with its two vectors: refused (CHull has two definitions); only the vectors moved.
- Event ids in assets_011, assets_r417 and vehiclelist: wrong side of g_uiItems3ECA68 each time (rule 6 in final-link.md "dp1").
- Row 362 has a whole second header group (0xA0 bytes) without constants or start-up code; row 365 lacks matrixaxes.h's four vectors but counts its numbers. B's last step.
- The guessed zero vectors in hud_012 (18), C_vt_003ABE9C and four others leave 144 + 64 bytes in .bss that the game does not have. No replacement found; kept because the
  order of G's constants needs their numbers.
- Left alone: g_blurSlotTable (type unknown, 5 files declare it), g_textBank and the five stand-ins inside g_world (IN_OBJECT cost matches in earlier batches), g_minusSign,
  g_hudSafeBottom/Right, g_breakerRandScale, g_feBackgroundWidth (an alias costs a match), g_graphicsManager, g_streakVerts, krInvFadeStep and D's 21 moves (a range of files only),
  D's 57 renames (not wanted).

7. Where it stops saying something about the original
A, B, E, F and L are through except for the rows named above. What remains is names whose hash fits, vtable order, literal order, 4-byte roundings and zero gaps no
code reads. Real facts are still to be had from: the five g_world parts and g_textBank, g_blurSlotTable's type, CB3Game's real constructor, the player records as
members of CNetSession.
