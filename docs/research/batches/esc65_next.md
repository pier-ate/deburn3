esc65_next: the next biggest final-link cause after esc64 (2026-10-13)

LINK STATES (all --data-at-orig --data-redirect --blob-libs)
run                          identical  masked-equal  differs  MATCH-lost(differs)  A           B
build/finallink_esc65 start  887        1,155         2,171    563                  239 (+13Aw) 311
build/finallink_esc65b       847        1,173         2,195    581                  (p580 mid-edit: 0x809D0/0x80BB0 became blobs, cost 152)
build/finallink_esc65c end   907        1,333         1,975    367                  15          352
p580 (CExtrasCredits/EntityMgr_Prepare) landed between start and end, so the totals mix both agents' work.

CURRENT TOP CAUSES (finallink_esc65c, harness MATCH that differs = 367)
cause                                                                    fns   orig bytes
B: a direct neighbour is a NONMATCHING draft (esc58 group 1)             319   97,616
   most-blamed drafts: 0x1C1B20 SetupFontText 19, 0xD4700 18, 0x1C6850 CFeTexDict::Alloc 16,
   0x1B2C60 Utf8ToUnicode 12, 0xCCC90 12, 0x1AE340 11, 0xB9620 11, 0xCBE40 11, 0x15F10 LoadStep 10, 0xC9240 10
B: only MATCH neighbours, one of them differs (cascade)                  26    6,720
B0: no differing neighbour                                               8     2,960
A: not-emitted neighbour (src function inlined, original calls it)       10    2,448
A: nofunc (interior call target, split candidates, esc64)                4     416
A: init-blob constructors                                                6     2,768
A: blob 0x1752A0 (#if 0 draft, ai_016)                                   1     48
B first differing instruction: instruction order 206 (74 at entry), register choice 94 (47 at entry),
push/pop set 17, XMM numbering 13, call vs inline 10, frame size/alignment 6, operands only 4, ret N 2.
Register-parameter view (sublink of all src objects, convcmp.py): 441 of 2,605 harness MATCHes have other
register params than the original; most "ecx->eax" are virtuals whose vtable is only in the data blob (artefact
of the DLL sublink). Classes among the esc65b final-link differs (before the wrapper fixes): lost EBX 24,
lost ECX 15, gained EBX 8, ECX->ESI 7, lost EAX 7, lost EDX 6. Sublink count 449 (base) -> 447 (Register fixes)
-> 441 (corona/playercarrumble/vehiclemodel fixes).

RULE FOUND (esc65)
A matched register-parameter function that loses EBX/EDX only in the final link has an aligned ancestor in another
TU (usually a NONMATCHING draft holding a CVec4) calling straight into its subtree; harnesses can't see it.
Find it by object bisection over the function's original-call-graph ancestors (build/agent_esc65/ancbis.py, on a
snapshot of finallink objects, 15 s LTCG DLL links), locate the edge with pathfind.py, and put an esc44
static __forceinline wrapper on the aligned ancestor's direct call into the path.
Also: finallink.src_va_map now tells overloads apart that differ only in builtin parameter types
(builtin_param_codes): SetItem 0xEF600 had stayed a blob for that alone, costing 135 group-A functions.

FIXES
va        | size | result in link (esc65b -> esc65c) | attempts | note
0xEF600   | 0x660| blob -> draft in link              | 1 | finallink overload fix (tools/finallink.py); A 239 -> 15 with p580's
0x111BD0  | 0x100| blob -> draft                      | 1 | B3_FINAL_DRAFTS guard (surfaces.cpp)
0x152800  | 0x300| blob -> draft                      | 1 | B3_FINAL_DRAFTS guard (audio_019.cpp)
0x453F0   | 0x4D0| blob -> draft                      | 1 | B3_FINAL_DRAFTS guard (sparks.cpp)
0x1AEDB0  | 0x70 | differs -> masked-equal            | 2 | wrappers in trafficmodels.cpp (UpdateLoad) + race_003.cpp (LoadRaceFlow)
0x1AEE20  | 0x90 | differs -> identical               | (same)
0x190430 0x146A70 0x134AC0 0x136210 0x160840 | | differs -> masked-equal | (same, callers of the above)
0x44E10   |      | differs -> masked-equal            | 1 | corona.cpp FxScrapeAddPoint
0x44EF0   |      | differs -> masked-equal            | 1 | (same)
0x3B0B0   |      | differs -> identical               | 1 | corona.cpp FxSkidAddPoint
0x1C9500  |      | differs -> identical               | 1 | playercarrumble.cpp CtlStreamWrite
0x1C9580  |      | differs -> identical               | 1 | playercarrumble.cpp CtlStreamRead
0x31010   |      | differs -> masked-equal            | 1 | vehiclemodel.cpp CallFixupLoadedModel
0x32580   |      | differs (still)                    | 1 | water.cpp CubeDrawEffectStrip removed one culprit; rest in entitymgr.cpp (p580) + environment.cpp
0x16F400  |      | differs (still)                    | 1 | ai_005.cpp SteeringUpdateAvoidance removed the ancestor cause; now lost via a non-ancestor
Regression seen, not attributable to these edits: 0x6E1B0 FlowState170_Mode1 masked-equal -> differs; 0x14D5F0,
0x14D8A0, 0x14DB50, 0x14E7D0, 0x151490 (audio_015, edited by another agent during the run).

Open culprits (ancbis, build/agent_esc65/anc1.log), for the next round:
0x3A740 <- app/boottask + debug/entitymgr; 0x63A80 <- C_vt_003ABEDC; 0xCFCC0 <- C_vt_003ABE14; 0xD3F30/0xD45E0 <-
C_vt_003AC108; 0xF8590 <- C_vt_003AB490; 0x111680 <- trafficmodels (another path); 0x131780 <- C_vt_003B1188;
0x152330 <- audio_015 CTrackAudio::Update 0x14C880 -> 0x152290 (file busy); 0x1574A0 <- C_vt_003AC044 + C_vt_003AB4E0;
0x158B10, 0x17DC40 <- C_vt_003AB500 (busy); 0x172BC0/0x172D20/0x18E2A0 <- C_vt_003B1204 Slot1/Slot4 (not aligned:
other mechanism); 0x17DCA0 <- score + vehiclemodel; 0x17DEB0 <- hud_001; 0x1976D0 <- assets_001; 0x1A0B00 <-
world_008; 0x1AD050 <- C_vt_003A939C; 0x1B2FF0/0x1B8EF0 <- C_vt_003ABE74; 0x1BF640 <- race_001; 0x1C9200 <-
feloadtask + C_vt_003ABEFC; 0x6E0C0/0x6E220/0xB50C0 lose EBX with their own object alone.

HARNESS COUNTS (progress.py --force, before = after)
world/trafficmodels 32/66, race/race_003 15/19, score/score_007 1/3, vehicle/surfaces 15/37, audio/audio_019 3/7,
render/sparks 9/10, physics/corona 14/54, vehicle/playercarrumble 24/58, render/water 7/20, vehicle/vehiclemodel 21/34,
ai/ai_005 6/7, frontend/widgets/carstats 10/18, net/C_vt_003AC6E8 34/58, traffic/C_vt_003B1188 15/28,
vehicle/vehicle_001 8/19, world/world_001 0/2. No match lost.
Note: harness/vehicle/playercarrumble.drv.cpp had another agent's uncommitted edits during the run (I did not touch it).

CHECKS
relocs.py && delink.py: sha1 2b25b18c... == TARGET (delink unchanged). finallink.py's change only affects
src_va_map (finaldiff imports finallink; no other tool uses src_va_map).

MERGE ITEMS
- C_vt_003AB500.cpp, audio_015.cpp: apply the esc65 wrapper once their current editors finish (0x158B10/0x17DC40, 0x152330).
- debug/entitymgr.cpp (p580): culprit for 0x32580 and 0x3A740.
- Promote build/agent_esc65/{sublink,convcmp,ancbis,pathfind,cc}.py into a tool (e.g. tools/ebxhunt.py) if the
  next round applies the rule widely. Do not name a script bisect.py: it shadows the stdlib module and fork-bombed.

SPLIT CORRECTIONS: none.
symbols.csv rows: none (no new addresses).

FILES CHANGED
tools/finallink.py
src/vehicle/surfaces.cpp
src/audio/audio_019.cpp
src/render/sparks.cpp
src/world/trafficmodels.cpp
src/race/race_003.cpp
src/physics/corona.cpp
src/vehicle/playercarrumble.cpp
src/render/water.cpp
src/vehicle/vehiclemodel.cpp
src/ai/ai_005.cpp
docs/research/final-link.md
docs/RULES.md
