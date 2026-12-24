m4c (Opus escalation, wave i): HUD, menu screens, camera, 2D, strings: the ones m3c did not reach. STATUS: complete
1 new MATCH (0x1634A0, 383 bytes; harness and whole-program relink), 0x1B58E0 47 -> 14 in src/, no MATCH lost.

va | size | status | attempts | note
0x001634A0 | 383 | MATCH (60 -> 0) | 23 | l4c's equal arms in both loops + the track pointer read once through volatile before loop 2's test
0x001B58E0 | 437 | NONMATCHING 47 -> 14, kept in src/ (task item 1) | 1 | equal arms without a match, as the task asked
0x0015F5E0 | - | NONMATCHING 22 | 47 | 16 with g_camAimLimit read through volatile (not kept); the rest 16-232
0x0005F0A0 | - | NONMATCHING 58 (builds as 59 now, see CHECKS) | 51 | 58-151; fewest edits with `c.lo == *(volatile int *)&slot.lo && c.hi == slot.hi`
0x00073CE0 | - | NONMATCHING 31 | 15 | 31-338
0x00015F10 | - | NONMATCHING 34 | 13 | 34 in every form
0x00082010 | - | NONMATCHING 8 | 36 | 8-91; volatile m_2C = 0 after both .row stores: the order agrees but for that one store
0x001C1CB0 | - | NONMATCHING 8 | 25 | 8-424
0x001C1060 | - | NONMATCHING 15 | 25 | 13 with `next` read through volatile in the early exit
0x0007C060 | - | NONMATCHING 15 | 24 | 23-101
0x001B2F90 | - | NONMATCHING 16 | 43 | 16-57
0x00085F70 | - | NONMATCHING 17 | 39 | 17-47; volatile m_0B store + m_layers read: only registers left, still 17
0x001C2790 | - | NONMATCHING 19 | 47 | 15 (int-pair quotient, pivot and a through volatile): all but the m_28 store / pivot load
0x00054700 | - | NONMATCHING 13 | 51 | 13-149; a volatile store of `row` puts every slot right (score 54): row needs one more reference
0x00056300 | - | NONMATCHING 6 | 37 | 6-79; the reload order of t and 0.5 never changes
0x0004FCA0 | - | NONMATCHING 7 | 26 | 7-226
0x0004E960 | - | NONMATCHING 8 | 13 | 8-196
0x0005DD40 | - | NONMATCHING 31 | 14 | 42-121; the game scales d.x in place in XMM2 first, ours the other component
0x0005DFD0 | - | NONMATCHING 34 | 10 | 34-254; keeping pen.x in a local reorders the whole loop (176 and up)
0x0008BFF0 | - | NONMATCHING 33 | 23 | 30 with both icon cell stores volatile (.c, then .a, after the pivot), not kept
0x000837F0 | - | NONMATCHING 48 | 19 (2 more did not count: 1 compile error) | 48-1141; a volatile store in the loop stops the unrolling (1136)
0x0005C380 | - | NONMATCHING 124 (127 in the scratch score) | 12 + 1 compile error | 127-267, frame 0x164 in every form. Slot reading: ours has e2 (0x58 / 0x5C)
   among the strip origins; in the game it lies above the 16-byte vector at 0x68 (0x78 / 0x7C). Declaring, naming or building e2 otherwise does not move it.
0x4E960, 0x15F10, 0x73CE0 and the group 4 functions had fewer than the 25 builds asked for or planned.

RULE (lead, one function): the game loads a pointer member in front of an if / else, both arms use that register, and the same member is loaded again later:
one volatile read of the member into a local before the test (0x1634A0 loop 2: 39 -> 0 with the other two levers in place).

ODD FORMS IN src/ (all defined C++, commented)
0x1634A0: two equal-arm ternaries, one volatile read. 0x1B58E0: one equal-arm ternary, without a match (task item 1).

BEHAVIOUR: no difference found or made in 0x1634A0 and 0x1B58E0. The other src/ changes are FUNCTION notes only.

CHECKS
progress.py --force on the 8 edited TUs and ai/C_vt_003A9398 (its harness includes cameratuning.cpp): all build.
tuscore --cmp against scores saved before the edits (7 of the 8 TUs): 1 gained, 0 lost. screens_030 had no saved baseline: BoardApply 33, 2 of 3 at 0, note only.
0x5F0A0 shows 58 -> 59. I changed only a comment there, and my scratch builds of the untouched source already gave 59, so it is not from this batch.
   Likely the baseline came from a build older than a shared header change (include/game/input.h is from 20:11 today); not tested.
branchmap --slack 0 on both functions: 0 rows. fieldcheck: 0. constset: 0. argroles: no rows. annbind, gate m4c: 0 errors, 0 warnings.

LINK: 1 relink (build/relink/m4c_a on build/ltcgfull_i14, cameratuning.cpp + timer.cpp): gained 0x1634A0, lost 0. The later edits are notes, not relinked.

MERGE ITEMS: none new. SYMBOLS: none. SPLITS: none.
Files: src/camera/cameratuning.cpp, src/cg1/timer/timer.cpp; notes only: src/game/eventrecords.cpp, src/frontend/screens/screens_021.cpp,
src/cg1/render2d/render2d_005.cpp, src/hud/strikeout.cpp, src/frontend/screens/C_vt_003ABEEC.cpp, src/frontend/screens/screens_030.cpp
