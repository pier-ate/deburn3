h5f (Opus): harness matches that do not hold in the whole-program link. Snapshot build/ltcgfull_h2 (3,631), ROOT_ORDER=1.
Null relink: 0 gained, 0x155CB0 / 0x1654F0 "lost" (functions renamed in the working tree, snapshot objects have the old names).
Final relink build/relink/h5f_c: +18 gained, 4 "lost", all renames that landed after the snapshot (0x3B350, 0x44EF0, 0x155CB0,
0x159060). Its total (3,646) mixes old objects with new annotations: do not quote it. It contains two config rows and one
merge item that are NOT in the tree (below), plus the already committed sources of h3g / h3s.
Not run: a relink on the new HEAD snapshot (ltcgfull_h3 was still being linked; asked not to start one).

FUNCTIONS (snapshot score -> relink score)
va       | snap | relink | cause and change
0x156D50 | 20   | 0      | CQuatPos::ToMatrix 0x13E50 seen as writing only its result; src/app/app_001.cpp (rule 1). Not CText3D::Draw
0x156F20 | 21   | 0      | same
0x42BC0  | 4    | 0      | same (its ECX/EDX rotation; the harness has the opaque stand-in quatpos_opaque.h)
0x15BEF0 | 45   | 0      | same
0x393C0  | -    | 0      | gained in the same relink (render_009, a ToMatrix caller); cause not isolated
0x782F0  | 65   | 0      | kPlayTextSep's contents were not visible, so the inlined WStrLen kept its first test. The module's 12 .rdata
         |      |        | tables (0x38FE70-0x38FFD0) are now defined in src with the XBE's values
0x769F0  | 30   | 0      | NEEDS CONFIG ROW 1 (g_mode_4D4C74 must escape)
0x81BB0  | 208  | 11     | NEEDS CONFIG ROW 2 (g_44D1BC); still open, see REMAINING
0x74C60  | 77   | 0      | NEEDS MERGE ITEM 1 (IsRegionAvailable 0x158920); was "link-only lead not worked" in f42i
0x76110  | 18   | 0      | harness NONMATCHING: CONV_ALIGN16_OBJ before the fader block gives the game's `and esp,-16; sub esp,8`.
         |      |        | Harness 36 -> 45 (the one score that got worse; only the frame differs). Counts only in the link
0xD5180  | 34   | 0      | holds with the committed render2d_005.cpp, no change of mine
0x15F0A0 0x162A90 0x1645A0 0x164DB0 0x1659A0 0x1C35B0 0x1772A0 0x1B64E0: hold with sources committed after the snapshot; none is mine

CONFIG ROWS (proposed for config/data_cppescape.csv; tested as linker /EXPORT:..,DATA flags, not through the csv)
1. 0x004D4C74,g_mode_4D4C74,h5f: escaping it gains 0x769F0 (relink h5f_b)
2. 0x0044D1BC,g_44D1BC,h5f: 0x81BB0 208 -> 11 (relink h5f_b; profile block like its neighbours; no match by itself)

MERGE ITEM 1 (src/camera/camera_004.cpp, 0x158920; tested in a scratch copy: harness MATCH, relink gains 0x74C60)
  in the second loop:   char name[16];   ->   char buf[16];
                                              char *name = buf;
  scratch file: build/agent_h5f/v/r_name.cpp. Three other forms were not measured (time limit).

RULES
1. A callee that reads or writes through a local pointer / reference (to a member of *this, or to a local array it passes on)
   is memory-opaque to its callers; the same body through `this` or the array name lets LTCG see that it writes nothing
   else. Its own code does not change. The callers then reload fields after the call, and scratch-register rotations
   (ECX/EDX, EAX/ECX) in front of the call change too. Evidence: 0x13E50 with `const CVec4 &translation = pos`,
   `const CQuat *q = &rot` or `const CQuatPos *q = this` (each 0, four callers 4/20/21/45 -> 0); 0x158920 (0x74C60 77 -> 0).
   Without effect on 0x13E50: extern inline, inline helpers, a value copy. Without effect on 0x158640 / 0x158680: a pointer
   into a const global table, a reference to a by-value parameter. This answers esc517's open question for ToMatrix.
   Harness side: a real body linked in place of an opaque stand-in can need the same local.
2. Test which callee matters by putting `__asm { nop }` at its start in a scratch copy and scoring the caller. A probe only.
3. A folded first test of an inlined strlen (`xor ecx,ecx` then straight into the loop) = the string is a const array whose
   contents the module sees: define it in src.
4. A frame note that says "tried, worse" from a harness may be wrong when the harness gives another entry alignment than
   the link: 0x76110's CONV_ALIGN16_OBJ was rejected at 45 several times and is exact in the link.
5. ebxhunt.py sub takes one --cc with a list; a repeated --cc keeps only the last.

REMAINING GAP (harness matches that still differ), by cause
- scoring artefacts, instructions agree: 0x6E730, 0x6EEE0, 0x1B3190 (ICF twins), 0x17EE00 (one-past-the-end bound)
- callee visible as pure: 0x81BB0 (11). `__asm { nop }` in FindTrackIndex 0x158640 or GetTrackNameId 0x158680 gives 0, but no
  plausible source form did (9 of the TU's pointer / reference / extern inline forms, about 20 forms of the caller)
- alignment walk / frame: 0x14170, 0x214B0 (studied before, not retried); online 0x9F790, 0xA66A0
- wrong convention of a callee: 0x26A70 (0x111750, NONMATCHING 37, 70+ forms logged), 0x14B600 (MakeSoundPath 0x1CC260 takes
  a parameter in EBX, the game in ESI)
- order of two loads, not worked: 0x5F4A0, 0x2AEA0; one push/mov: 0x15A60
- audio and soundtrack screen (other agent): 0x152F30, 0x13B270, 0x13B480, 0x135900, 0x84B10, 0x84BA0. Try rule 1 on callees
  after which the game reloads
- not looked at: 0x3E520 (879), online / debug 0xA2640 0xFAC70 0xB4B10 0x1A99F0 0x1AABD0 0x1AA990
- newer harness matches whose source the h2 snapshot predates (retest on h3): 0x182920 0x186030 0x184590 0x185360 0x128A20
  0x1994D0 0x1073E0

HARNESS REPAIR (FULL-MATCH / FULL-BETTER in fullscore.py on h5f_b: 3 / 60): no harness match gained
- 0xE68F0 (widgets agent): harness 45, link 0. The harness puts `mov [ebx],eax` and two sprite stores earlier. No single
  non-conflicting real object in front of the harness changes it; the nine objects that define a stand-in's function again
  could not be tested (list: C_vt_003AB4A0, C_vt_003AB500, widgets_007, render2d_005/006, unicode, string_001, camera_001/005)
- 0x137F50 (audio): harness 6, link 0: one mulss / mov pair. 0x13FB30 (audio): 16 / 0, not worked beyond h2h
- 0xE6320 81 / 8, 0xCB5F0 62 / 25 (widgets), 0x4E450 187 / 79, 0x4FCA0 130 / 67 (hud), 0x168380 385 / 88 (ai), 0x116E30 96 / 37:
  tune these against the link, not the harness

CHECKS (progress.py --force, tuscore --cmp; no DRIFT line in the last run of any TU)
- against scores saved before my first edit: app_001 7/8, assets_004 1/1, assets_005 1/1, render_016 2/2, players 3/5,
  C_vt_003ABFEC 4/4, C_vt_003ABE6C 2/3 (0x76110 36 -> 45). 0 lost
- TUs whose harness includes app_001.cpp, against their last build: corona 36/54, traffic_001 11/13, movieplayer 1/2,
  C_vt_003AA0C4 5/7, cameratuning 39/43, render_009 7/8, C_vt_003B1188 22/28, trafficmodels 57/66, vehicle_004 11/13,
  C_vt_003B1204 12/13. 0 lost, none worse. Limit: a last build made by another agent after my app_001 edit already contains it
- 0x15C130 220 -> 210 and 0x170B30 25 -> 13 got better in these runs; I did not check whether my edit or a landing did it
- PC port not built: it must not define the 12 kPlay* tables a second time

FILES CHANGED
src/app/app_001.cpp
src/frontend/screens/C_vt_003ABFEC.cpp
src/frontend/screens/C_vt_003ABE6C.cpp
harness/frontend/screens/C_vt_003ABFEC.drv.cpp
build/reports/h5f.txt
Edited and restored to HEAD: harness/frontend/screens/C_vt_003ABE6C.drv.cpp

Scratch tools (build/agent_h5f/): full.py (relink + score a few functions), multi.py / sl.py (sublinks), hyb.py (a TU's harness
objects with real whole-program objects in front, one at a time), probe.py (rule 2).
symbols.csv rows: none. Split corrections: none. No behaviour bugs found.
