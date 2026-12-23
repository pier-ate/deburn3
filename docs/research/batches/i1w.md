i1w: front-end widgets (13 files), wave i

before = build/agent_i1w/base.json (tools/tuscore.py); after = progress.py --force of the three changed TUs.
No new MATCH, 0 lost, 6 improved (the scores are harness scores; see "Link" below).

== Results
va | size | status | builds | note
0xDF960 | 482 insns | NONMATCHING 114 -> 8 | ~330 | rules 1-4; left: SIB order of two g_pickReverse byte loads, one push / lea pair at FormatInt (25 forms: same)
0xE12D0 | 456 insns | NONMATCHING 368 -> 234 | ~420 (mut.py) | statement order, the angle in a local, the parent sprite read per store
0xDA0B0 | 535 insns | NONMATCHING 165 -> 112 | ~160 | rule 5; left: pt / size slots swapped, the zero in xmm0 (game xmm2)
0xC7FF0 | - | NONMATCHING 135 -> 113 | ~180 | banner and arc as two inline helpers (one alone: 141 / 135); left: slot packing
0xDDCF0 | 326 insns | NONMATCHING 60 -> 48 | ~140 | rule 6; left: the helper's sum shares off0's slot, layer address SIB order
0xD5AD0 | - | NONMATCHING 123 -> 121 | ~500 | no offset local for the first single pair; loop bodies (420 forms) not better
0xC28B0 | 465 insns | NONMATCHING 267 unchanged | 37 | shared list / block / layer variables, row helpers, member helpers, blocks: all 267
0xB8BC0 | 339 insns | NONMATCHING 49 unchanged | ~100 | a sprite local (chained assignment, helper, id local): 139 / 168; mut.py: none
0xE0740 | - | NONMATCHING 21 unchanged | 57 | status / lock as helpers with signed / unsigned tests, both orders: 21-78
0xD77A0 | - | NONMATCHING 109 unchanged | ~160 | outline / icon / text / uv / rotation / corner helpers in every combination; mut.py: none
0xD6D20 | - | NONMATCHING 111 unchanged | ~240 | event arm first gives the game's arm order but puts the `if (show)` join after it (152)
0xD4C80 | - | NONMATCHING 243 unchanged | ~200 | 244 needs uninitialised locals (esc632): not used
0xC5B20 | - | NONMATCHING 315 unchanged | ~90 | one mut.py pass
0xD4080, 0xCA8F0, 0xC9B00 | - | NONMATCHING unchanged (9 / 16 / 8) | one mut.py pass each | CA8F0's cut copy scored 18, so its pass is only a hint
0xC1BD0 | - | NONMATCHING 20 | 0 | read only: the cut copy does not link (virtuals removed)

== Rules
1. Two tests of one value against -1 stay two compares only if their types differ: `id == 0xFFFFFFFF` (unsigned) in the lock
   helper, `id == -1` in the status helper. Two signed tests fold (0xDF960: `cmp esi,-1; je` twice; 98 -> 48). An `unsigned`
   PARAMETER does not do it (98). h1i found the same in 0xE0740.
2. `m_layer + 10`, `m_layer + 11`.. read from the member in every sum keep the layer in its own register (lea x4); a named
   `layer` local is destroyed by the last sum (0xDF960 prologue). The statement order of the sums is the order in the code.
3. A CVec2 local passed by address keeps its slot to the end of its scope: closing its block before the last statement, with
   the last vector written as one sum (`q = Point() + CVec2(w, 0)`), lets q's temporaries take its slot (0xDF960 36 -> 28;
   either half alone 43).
4. A texture pointer that lies inside g_carSlots (0x464018..) escapes in the game: escape it in the driver. The load then stays
   behind the float stores before it (0xDF960 28 -> 8; h1i did it for 0x464514).
5. A count stored between two switches over the same region: helpers that each read m_region (0xDA0B0 145 -> 131). With the region
   in a local VC threads the jumps and copies the following block (245).
6. All vectors of a sprite built before its first store = all live at once = more slot pairs (0xDDCF0 60 -> 48).
7. escadd.py over the 13 files, everything escaped at once: no function improves, 16 LOST rows (build/agent_i1w/escadd.tsv).
Tool notes: build/agent_i1w/cut.py cuts the TU down to one function, its callees and N levels of callers; a build of
C_vt_003AB4D0 drops from ~10 s to ~0.7 s with the same score for most functions (0xE12D0 369 for 368, 0xCA8F0 18 for 16). mut.py /
v.py take the copy through B3SRC. It fails to link where a removed body is a virtual (0xC5B20, 0xC1BD0, 0xC28B0) and
gave no score for 0xC7FF0.

== Link
One relink, all three TUs replaced (build/relink/i1w, log build/agent_i1w/relink.log): 3799 -> 3800, gained 0x186030, lost 0.
0x186030 is in src/physics/corona.cpp, which I did not change (another agent has it modified in this worktree) and whose object
came from the snapshot. I did not find out why it counts as gained and made no null relink: don't credit it to this batch.
va | link before (ltcgfull_h20) | link after | harness after
0xDF960 | 201 | 131 | 8      (the link still differs in something the harness does not show: next lead)
0xE12D0 | 370 | 238 | 234
0xDA0B0 | 167 | 114 | 112
0xDDCF0 | 64 | 52 | 48
0xC7FF0 | 135 | 113 | 113
0xD5AD0 | 123 | 121 | 121
Command:
python tools/relink.py i1w --dir D:/Projects/burnout3recomp/build/ltcgfull_h20 --score
  --replace src/frontend/widgets/C_vt_003AB4D0.cpp=frontend__widgets__C_vt_003AB4D0
  --replace src/frontend/widgets/C_vt_003AB490.cpp=frontend__widgets__C_vt_003AB490
  --replace src/frontend/widgets/C_vt_003AB5D0.cpp=frontend__widgets__C_vt_003AB5D0

== Behaviour
No behaviour bug found and none of the changes is meant to alter behaviour. switchcheck (9 SAME, 0xC8F10 ARMS? is in a function
I did not change), constset (0 rows), argroles (no CROSS / ADJ), websubst_check (0 bad), annbind (0 rows).
switchcheck, constset and websubst_check ran before the last two 0xE12D0 edits; argroles and annbind after them.

== Merge items
- include/camera/tracktables.h IsEventLocked: `index == 0xFFFFFFFF` instead of `index == -1` would replace the TU-local
  SatNavEventLocked. Not tried on the header's other users.

== Split corrections
none

== symbols.csv rows
none

== Changed files
src/frontend/widgets/C_vt_003AB490.cpp
src/frontend/widgets/C_vt_003AB4D0.cpp
src/frontend/widgets/C_vt_003AB5D0.cpp
harness/frontend/widgets/C_vt_003AB4D0.df960.cpp
