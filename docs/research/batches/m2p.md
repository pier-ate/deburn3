m2p (Opus): declared parameter order as a tree-wide search; physics and online screens
STATUS: complete. 1 MATCH ready as a merge item (0x136610 28 -> 0, also in the link), 1 improved in my files (0x12C860 10 -> 4), 3 improved
by merge items, 0 lost. No header changed by me.

1. PARAMETER-ORDER SEARCH
How: tools/argorder.py over all 545 TUs (10,798 paired call sites), then a stricter pass (build/agent_m2p/po.py per argument pair, po2.py
for sites argorder cannot pair, ev.py for the order the arguments are computed in). Repeated on a complete fresh rebuild. Calls of unmatched
functions: 1,583 aligned, 5 of the game's calls not aligned. Everywhere else the set-up order already agrees.
The other argorder verdicts (--pinned --all-callees): 1,058 callees, 0 SWAP / MEMBER candidates outside the table.

callee | our order | order the game's sites show | sites agree / disagree | unmatched callers | result
0x1C99D0 FindBankSound | id, bank, flags | bank before id | 50 / 2 | 0x136610 28 | WRONG ORDER: 28 -> MATCH, 0 lost
0x1C4EE0 SetupStyledTextB | u0 u1 height style text scale .. | style behind text and scale | 2 / 5 | 0xC6720 395, 0x18F060 389 | WRONG: 363, 0 lost
0x1C1BF0 SetupStyledText | u0 u1 height style text anchor .. | style behind text and anchor | 3 / 2 | 0x18F060 389 | WRONG: 373, 0 lost
0x1C81C0 Draw2DTriangles | tris, colour, .. | colour before tris | 0 / 1 | 0x48C00 463 | WRONG: 457, 0 lost
0x458C0 DivideInPlace | v, s | hidden result pointer crossed | 0 / 1 | 0x459C0 114 | reversed: no change
0x11AC30 AddContactTriangle | car tri surface acc | mixed | 1 / 1 | 0x11AEF0 144 | 3 orders no change, (car,surface,tri,acc) loses its own match
0x1A6070 RunLink | - | one site | 1 / 1 | 0x1A3470 52 | 6 orders: none better, 5 lose a match
0x111620 AddCrashedCar | one argument | scheduling | 2 / 1 | 0x1A2B20 | not an order
0x1B2230 IntersectSegmentTriangle | - | scheduling | 9 / 1 | 0x1B24A0 46 | 4 orders, each loses 2-4 matches
0x178310 LanesAreSideBySide | - | scheduling | 9 / 1 | 0x176290 100 | 4 orders: none better
0x163440 BlendKeys | - | register rotation | 4 / 1 | 0x15F5E0 22 | 5 orders: none better
0x173C60 ClearAhead | - | scheduling | 21 / 1 | 0x176290 100 | reversed: 0x16D420 449 -> 461
0x05AA60 SetPromptText | - | mixed | 31 / 3 | 0xB8BC0 0xC4AC0 0x57FA0 | not tried: 28 matched sites fix the order
0x1C1B20 SetFontText | - | mixed | 72 / 2 | 0x9CB60 0xEBE20 | not tried: matched sites fix it
0x1C6850 CFeTexDict::Alloc | settled, left alone
0x174960 KeyAcquire | computation order only | | 0x18D790 | already tried in full by h3c
The matched callers are blind to all four wrong orders: they stay matched either way.

Orders tested because no visible disagreement proves them (single caller or no matched caller), none better:
physics_002: SetPartMatrix, MovePartClamped, ClampToBounds, AxisAngleBetween, GetBox, PartAnchor, Func_130B40, Func_129640
physics_003: PartAnchor, DrawDebugLines | ABE7C: Func_ED090, SetRowIcon / Header / Label / Count | ABF9C: GetBuddyName, IsPending,
FormatRankField, GetRankField | ABF84: Func_96FE0, FormatWithText | ABF34: SetRowStyle, SetRowIcon, SetRowLabel, SetPlayerHeadsetStatus,
Func_D4700 | ABE74: SetRowLabel, SetRowHeader, SetRowCount, Func_D4700 | others: AssignAmbientSlot, InitRacerSlot, LinkSlot, ClearRecordSpeed,
SetLargeHold, FlashPart, DetachPart, ProfileAdd, Func_198250, PackPeer, DequantVertex, TriangleNormal, KeyLookup,
FormatThreeNumbers, FormatTwoNumbers, AILaneLerp, CalcRiskOfPosition. (About 65 builds, 0 gains: without a visible disagreement at a
game site a new order is not worth testing.)
ScoreComboAttach and PlayEffect as well (PlayEffect scored in gamemodes_003 only, not in physics_002). Not really tested: Func_197F90 (the tool
finds no two-argument use, nothing was changed) and GetSplineIndices (the reversed form was built, but its annotation no longer matched).

2. MERGE ITEMS (headers and folders I do not own; run in the worktree, dry run first without --apply)
a. python tools/reorderargs.py FindBankSound 3 102 --apply           0x136610 28 -> MATCH
   files: include/audio/soundparams.h; src/audio/ C_vt_003AD188 audio_006 _009 _011 _014 _015 _016 _017 _020 vehicleaudio vehicleaudioai;
   src/cg1/audio/audioengine; harness/audio/ audio_014.standins audio_015.drv audio_015.findbank audio_015.trkdata audio_017.drv
   audio_020.standins audio_022.engine .cpp and soundcore.standins.h
b. python tools/reorderargs.py SetupStyledText 10 0124567389 --apply
   python tools/reorderargs.py SetupStyledTextB 10 0124567389 --apply    0xC6720 395 -> 363, 0x18F060 389 -> 373
   files: include/frontend/feicons.h; src/cg1/render2d/render2d_005, src/frontend/widgets/C_vt_003AB530, src/vehicle/vehicle_012;
   harness/cg1/render2d/render2d_005.drv, harness/frontend/widgets/C_vt_003AB530.slot0
   style behind pivot; behind colour or font gives the same scores. Directly behind text / scale only 383.
c. python tools/reorderargs.py Draw2DTriangles 5 10234 --apply       0x48C00 463 -> 457
   files: include/cg1/twod.h; src/cg1/render2d/render2d_006, src/render/C_vt_003AB368; harness/cg1/render2d/render2d_006.drv
Checked with a, b and c together:
 - complete forced rebuild of a copy of the tree: 4,027 matched. The only TU below its earlier count was game_009 (2 of 3): another agent was
   changing it when I copied; the current sources give 3 of 3.
 - whole-program link (build/ltcgfull_i13, the 17 changed files replaced): 4001 -> 4002. Gained 0x136610 and 0x1C2D90 (the latter is m2c's).
   Listed as lost 0x19F1C0: the known annotation artefact from m1p's report, not ours.
 - No signature lets a missed call site compile silently, except a literal 0 passed for both pointers of FindBankSound (none exists).
 - No use in port/.
After a the text of config/symbols.csv row 0x001C99D0 stays right (registers unchanged).

3. FUNCTIONS
va | status | before -> now | builds | note
0x136610 | MATCH with merge item a | 28 -> 0 | 3 | parameter order of FindBankSound
0x12C860 | NONMATCHING | 10 -> 4 | 59 | in src: `const int &n = i` as the index of the wear store in BOTH arms that write it (one arm: no change).
         Left: the four offsets read once per pass (0xFD8, 0xFA8, model id, kind byte), still [offset + pointer]
0xA76D0 | NONMATCHING | 3 | 50 | clamp forms, ternaries, count store places: 3-78 (10 over the limit)
0xA3460 | NONMATCHING | 2 | 9 + 10 orders | ternaries in the clamp helper and behind it: 2-103
0xA9D10 | NONMATCHING | 19 | 6 orders | 19-21
0x12D640 | NONMATCHING | 70 | 24 + 7 orders | random step / conversion 70-131, index forms 70-150
0x9CB60 | NONMATCHING | 55 | 13 + 7 orders | the 16-bit sum: 5 spellings all the same code. `box ? text : text` 53 (not kept, no match)
0xEAC60 | NONMATCHING | 1 | 8 | scratch only (not mine): index references 222, ternary 1, store orders 71-73
0x18CBC0 | NONMATCHING | 2 | 12 | scratch only (not mine): size by reference, member or element forms 2, two forms 161-292
0x1AE340 | NONMATCHING | 89 | 4 harness forms | BlurSetup's stand-in takes p in ECX, the game EDI: 3 forms no change, one 125 with 2 matches lost.
         Most of the rest follows from the game's `and esp,-8`, which the whole-program link lacks too (87 there)
Not started: 0x9BF20, 0x12A210, 0x131F60, 0x12B390 (m1p had spent 12, ~35, ~100 and ~70 builds; I had no new lead for them).

The clamp (task item 3): no matched function in the game has it. The scan (build/agent_m2p/clamp.py) finds it in 0x9CB60, 0xA3460 (twice),
0xA76D0 and 0xB1EA0 only, all unmatched. In 0xA76D0 and 0xA9D10 the game's next scratch register is EDX where ours is EAX, in 0xA3460 EDX
where ours is ECX. My reading, not proven: the game's clamp uses one more temporary than ours. None of ~45 forms adds it without adding code.

4. RULES
a. A wrong parameter order shows in the UNMATCHED callers only; many matched callers prove nothing (FindBankSound: 50 sites agree, 2 do not,
   and the 2 are right). Test every callee with even one disagreeing site.
b. Base and index exchanged on fields read through one counter: `const int &n = i;` used in both copies of a statement that stands in two arms.
   It turned the other accesses to the SAME offsets too, but no offset that is read only once (0x12C860).
c. build/agent_m2p/bi.py lists functions whose only differences are such exchanges: 0x1935F0 1, 0x3C8A0 1, 0xEAC60 1, 0x18CBC0 2, 0x453F0 2,
   0x1C6850 2. (Rows, not scores; 0xD5AD0 was on the list and matches since m2x.)

5. BEHAVIOUR DIFFERENCES: none found. 0x12C860: branchmap --slack 0, argroles, fieldcheck, constset and --tunables all 0 rows.
   n refers to the loop counter itself, so the store goes to the same element as before.
CHECKS: physics_002 52/58 as before, tuscore 1 better, 0 lost; annbind clean. One relink used.
SYMBOLS: none. SPLIT CORRECTIONS: none.
FILES CHANGED: src/physics/physics_002.cpp
