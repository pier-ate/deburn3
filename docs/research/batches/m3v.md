m3v (Opus): vehicles, coronas / effects, cg1 maths and audio
STATUS: done. 1 new harness MATCH (0x110420), 0x115130 improved in the link (320 -> 109), 0 MATCH lost.

va | size | status | before -> now | builds | note
0x110420 | 449 insns | MATCH (harness) | 39 -> 0 | ~40 | `int n`, sec read through volatile in the j loop's test, g_streamIndex read again (no `index` local). The driver now escapes g_streamIndex, as the link does. Link: 92 (i14) -> all 449 instructions agree in relink m3v_b, but not counted there: three addresses overlapped (see BEHAVIOUR). That is fixed in src/ after m3v_b, so a full link has not confirmed it yet
0x115130 | 878 insns | NONMATCHING | harness 88 -> 159 ON PURPOSE; link 320 (i14) -> 109 (relink m3v_b) | ~30 + sublinks | the target copy was not the cause (relink m3v_a: 295, frame 0x124). The cause is l3v's shared push / offset pair; block locals again: frame 0x114, nearly all slots the game's. Left in the link: nd / pos slots exchanged, clamp slots 0x44 / 0x48 / 0x50 rotated, three arm vectors, `add eax,0x30`, two jmp over pads, one product's order; 11 forms of those all 109
0x10FCE0 | 371 insns | NONMATCHING | 89 (src unchanged) | ~77, OVER the limit of 60 | lead: d2 has no slot of its own, it is built in w's. `w = *s - *r`, test with w, then two floats and `CVec2 d2(d2x, d2y)`: every stack slot is the game's (score 116; 88 with volatile reads). Left there: the factor copied in the first dot, which exchanges XMM3/4/5 to the end. In the note
0x17C170 | 610 insns | NONMATCHING | 73 (3 reachable, stays out) | ~50 | a simpler form of the 3 found (in the note). The one row left is the entry test (`test ecx,ecx`, ours against the zero register)
0x17FB10 | - | NONMATCHING | 6 | 13 | volatile / equal-arm forms of def, state, kind, uv: 6-153
0x17F360 | - | NONMATCHING | 8 | 16 | order, volatile and equal-arm forms: 8-481
0x17E8A0 | - | NONMATCHING | 8 | 7 | the last store and the direction calls: 8-16
0x183140 | - | NONMATCHING | 6 | 9 | equal-arm forms of base / scale / the sum: 6-222
0x184BE0 | 433 insns | NONMATCHING | 38 | 36 | the two emit counts (volatile, order, in place in the globals, blocks), age, the corner differences, the loop: 38-161. A volatile n in nb gives the game's memory add in reverse roles (55)
0x18CBC0 | - | NONMATCHING | 2 | 19 | an Alloc of its own for the two byte requests, 19 forms of the sum: all the same code but two (6, 141)
0x18D790 | 169 insns | NONMATCHING | 27 | 17 | volatile reads of each field change nothing (27); equal arms 52-93; copies 28-58
0x11A810 | - | NONMATCHING | 18 | 12 | two volatile reads of car: 17 in every form of the compare
0x118410 | - | NONMATCHING | 116 (link 230) | ~38 | `at` as a plain struct 105 only in the cut file, 116 in the full one; shared vectors 154-277
0x1084E0 | 609 insns | NONMATCHING | 56 | 20 | row values against memory, box member order: 56-340 (20 more in the cut file, discarded: its base is 422)
0x112E70 | 409 insns | NONMATCHING | 119 | 16 | the entry reads of pair->a / b, objRef, rules, res: 119-288. Left: pair / slotB exchange ESI / EDI
0x1CC130 | - | NONMATCHING | 22 | 16 | 22-78
0x1CBE00 | - | NONMATCHING | 6 | 13 | 6-40
0x1CC910 | - | NONMATCHING | 17 | 33 | lead: 1000.0f stored as an int gives the game's XMM1 / XMM2 roles (2 masked rows) but other store / reload rows (39): the constant's register has one use too many in ours
0x1AF280 | - | NONMATCHING | 8 | 19 | side 2's store: 8-366
0x1AF980 | - | NONMATCHING | 15 | 19 | ClipAxis volatile / equal arms / struct / locals: 15-148
0x1AFC90 | - | NONMATCHING | 10 | 19 | same builds: 10-147
0x1B24A0 | 159 insns | NONMATCHING | 46 | 21 | volatile m_verts / m_dimB / second, equal arms, late verts: 46-164
0x105BD0 | - | not attempted | 51 | 0 | read only: the notes record about 1,200 builds of the same rows
0x11C7C0 | - | not attempted | 599 | 0 |
0x11D460 | - | not attempted | 602 | 0 |

RULES
1. A harness gain from sharing vectors between two inlined calls must be checked for the frame size in a link: 0x115130 went 320 -> 109
   when its harness score went 88 -> 159. ebxhunt.py sub --ltcgfull with the 124 vehicle / physics / game objects of the snapshot
   gives the link's score in ~14 s (109 there, 109 in relink m3v_b).
2. That sublink does not apply the data escapes, so it is wrong for functions that read escaped globals (0x110420: 66 there, 0 instructions
   different in the real link).
3. Escape in the driver what the link escapes before judging source forms (g_streamIndex, 0x110420).
4. An `int` bound alone keeps a table row across an inner loop; a volatile read of the index in the inner test makes VC read the row again
   (0x110420: neither alone gets below 39).
5. v.py-style cut files can only be trusted when the cut base equals the full score (0x1084E0 422 / 56, 0x118410, 0x115130 281 / 88).
6. "addresses map inconsistently" in fullwhy.py with both addresses in neighbouring objects = an access past the end of a small extern.

BEHAVIOUR
- Fixed: 0x110420's net stamps were `(&g_netStampLead8)[3..30]`, writes past a single int. In our link the words behind it are
  g_worldStreams, whose -1 words the function set to 0. Now an array of its own, g_netStampWords[28] at 0x003EBDCC (image: exactly
  28 words of -1, then floats). The definition needs the initial value -1; the port / play build must take it from the image.
- The same pattern stands in other files (not checked, not mine): (&g_hudHidden)[i * 0x27E0] (audio_015, entitymgr, gamemodes_007),
  (&g_73B934)[i * 0x27E0] (C_vt_003AC0A4), (&g_onlineActivePlayer)[i] (players, C_vt_003ABEEC, screens_022, gamemodes_007),
  (&g_raceViewReset)[i * 0x24] (gamemodes_007). Each reads or writes past a scalar extern unless the final link lays the data out itself.
- 0x110420 and 0x115130: branchmap --slack 0, argroles, fieldcheck, constset --tunables, switchcheck: nothing. fieldcheck reports 0x110420
  as not checked (it is a MATCH).

RELINKS (2 of 2)
m3v_a: surfaces.cpp with the whole-struct target copy: 0x115130 295, frame 0x124.
m3v_b: surfaces.cpp before the net stamp array: 4018 -> 4018, gained 0, lost 0; 0x115130 109, 0x110420 instructions equal, addresses not.
After the array: checked in the sublink only (0x110280 0, 0x110420 66, 0x115130 109, the same as before it).
(ebxhunt.py snap --ltcgfull also made one full link of the snapshot in build/agent_m3v/hunt, without a look at other running links.)

CHECKS
gate.py m3v: 0 errors, 0 warnings. My files re-scored; 509 functions of my folders compared with the start: 0x110420 gained, 0x115130 worse
in the harness (meant), nothing else moved.

MERGE ITEMS
- vehiclesim.h: g_netStampWords could be declared next to g_netStampLead8; it stands in surfaces.cpp.

SYMBOLS
0x003EBDCC,g_netStampWords,data,,likely,m3v,"int[28], init -1; ResetEntityTable 0x110420 sets the -1 words to 0"

FILES
src/vehicle/surfaces.cpp, harness/vehicle/surfaces.drv.cpp, src/fx/C_vt_003B122C.cpp (note only)
