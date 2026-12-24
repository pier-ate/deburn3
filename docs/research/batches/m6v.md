m6v (Opus): larger vehicle functions, then maths. Worktree wave-i. DONE.
1 new MATCH (0x1B24A0, harness and link), 1 small gain (0x18F060), 0 lost. 11 functions built, 343 builds. Six assigned functions got no build.

== TABLE ==
va | size | status | before -> now | builds | note
0x1B24A0 | 159 insns | MATCH | 46 -> 0 | 37 | verts, then the stride in a local, in front of everything (20); next step through `n ? n : n` (0)
0x18F060 | 723 insns | NONMATCHING | 373 -> 368 | 41 | the 1.0 in a local, plain C++
0x1084E0 | NONMATCHING | 56 | 57 | first block's structure found (76-103), but row 0 gets the best XMM register; the game spills it
0x112E70 | NONMATCHING | 119 | 50 | 111 with two equal-arm ternaries, not kept
0x118410 | NONMATCHING | 116 | 49 | slots only; 230 in the i15 link
0x11AEF0 | NONMATCHING | 144 | 53 | 94 with a volatile store, a do-while and two equal arms, not kept
0x1AFC90 | NONMATCHING | 10 | 24 | copy order of ClipAxis 1 and 3: 10-148
0x1AF980 | NONMATCHING | 15 | 0 of its own | its score moved only for the worse with the helper forms above (75-106)
0x1AF280 | NONMATCHING | 6 | 12 | block border, volatile stores, equal arms: 6-32
0x18D790 | NONMATCHING | 27 | 10 | rule A4 of m5b on mode / idx: 27-93
0x11ECF0 | NONMATCHING | 23 | 10 | +0x152A flag, Step arms: 23-123
0x11A810 18, 0x105BD0 51, 0x10AC20 36 | not attempted | - | 0 | diff read (the first two with source), no new idea
0x123FD0 338, 0x115130, 0x11C7C0 599, 0x11D460 602 | not attempted | - | 0 | no turns left; 0x123FD0 not even read

== RULES ==
1. (0x1B24A0, one case) A prologue whose field loads stand in another order than ours: name one factor of a product as a local and
   declare it first, right behind the value the game loads first. Naming verts alone gave 82, both together 20 (all loads, stores, slots).
   Which factor is named shows in the byte offsets of the two loads (m_dimB named 22, m_dimA named 20).
2. m5b's A4 lever (`int n = load; p += n ? n : n;`) confirmed on a second kind of site: the last single-use load of a loop, 20 -> 0 in one build.
   No effect on 0x18D790 (the value feeds `!= 0`) or 0x11ECF0.
3. (0x11AEF0) A condition variable of an equal-arm ternary behind its own test (`crash ? sf : sf` inside `if (.. && crash)`) helped only
   after the loop form was changed (100 -> 94), nothing before (116). Fits rule 40.

== LEFT, for the next one ==
0x11AEF0: from the volatile store of `acc.countFlat = 0` (116) + `if (n > 0) do {} while (i < n)` (100). Still missing: the game's second
  `test eax,eax` behind the loop guard. Then the turn from +0x181 on. Specs build/agent_m6v/w1.py .. w8.py.
0x18F060: the money tag's `sy - bar` is a local in the game ([0x94], read again for the backdrop); instructions then agree there but other
  vectors change slots (437-444). Slots first: game vp 0x30, window 0x40. Specs r2.py .. r5.py.
0x118410: game's at.x / at.y share the slots of st / ax, pos fwd's slot, the operator= result up's slot. Two late `add esp,4` differ only in
  the harness; at least the later one agrees in the link.

== WHOLE PROGRAM ==
One relink of two allowed: build/relink/m6v1 (i15 + vehicle_012 + math_001). Gained 0x1B24A0. Printed as lost: 0x458C0 (known rename) and
0x12AD60: also only a rename (its annotation has the new CgsID signature, the snapshot object the old one); dllcmp scores it 0 in this link.
A first start of the relink failed at once because I passed the TU name instead of the file path; it linked nothing.
I deleted game.dll of m6v1 after that check; the json and map are still there.

== BEHAVIOUR ==
No difference from the game found; no change of behaviour made. `one` and `n ? n : n` compute the same values.
argroles, fieldcheck, constset, branchmap --slack 0: no row for the two changed functions. switchcheck: nothing to report in the two TUs.
annbind printed nothing for src/vehicle and src/cg1/math.
progress.py --force and tuscore --cmp run for the six changed TUs: 1 gained, 1 better, 0 lost.
gate.py not run.

== UNSAFE FORMS == none. No volatile, block border or inline asm added. One equal-arm ternary (0x1B24A0, a MATCH), commented.

== FILES CHANGED ==
src/cg1/math/math_001.cpp (0x1B24A0 code; note 0x1AFC90)
src/vehicle/vehicle_012.cpp (0x18F060 code and note)
notes only: src/cg1/math/geometry.cpp, src/vehicle/C_vt_003B1108.cpp, src/vehicle/surfaces.cpp, src/vehicle/playercarrumble.cpp
No header and no harness file changed.

== MERGE ITEMS == none
== SPLIT CORRECTIONS / symbols.csv rows == none
