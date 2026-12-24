l4c (Opus escalation, wave i): camera leftover, HUD, menu screens, network. STATUS: complete

Matched 3 of 42 assigned; 32 functions had at least one build. Whole-program relink against build/ltcgfull_i13:
4001 -> 4004, gained 0x101790 0x15C130 0x161DE0, lost 0 (build/relink/l4c_a, one relink used).

va | status | before -> now | builds | note
0x15C130 | MATCH | 26 -> 0 | 20 | matrix copy as four CVec4 assignments through a named pointer (7 as one matrix assignment) + l3c's equal arms in Turn
0x101790 | MATCH | 7 -> 0 | 9 | peer pointer in two equal arms on `e`
0x161DE0 | MATCH | 14 -> 0 | ~70 | OVER the 40 limit (the score was falling: 36, 21, 7, 0). found flag + equal arms on `i < count`
0x1634A0 | NONMATCHING | 60 | ~95 | OVER the 40 limit. 29 at best, not kept; loop 1 exact, see below and the note at the function
0x837F0 | NONMATCHING | 48 | 31 | insensitive to the tail, index forms and vectors; body orders 73-419 (rule 25 forms included)
0x8C920 | NONMATCHING | 68 | 40 | two volatile reads give 6, then only `mov edi,0x2cb` six rows early (8 with SetCurrentScreen); not kept
0x7C060 | NONMATCHING | 15 | 24 | equal arms on the list pointer fix the DOWN arm, the up arm still folds the pointer (20-23)
0x5C380 | NONMATCHING | 124 | 8 | l3c's 145 form (all instructions, right frame) with origins in blocks, StripAt variants, vectors rebuilt: 145-317, same slots
0x159240 | NONMATCHING | 8 | 9 | equal arms on the base 8-23
0x102610 | NONMATCHING | 6 | 6 | equal arms on src / test 6
0x54700 | NONMATCHING | 13 | 8 | equal arms on row / award / extra / root 13-98
0x56DB0 | NONMATCHING | 3 | 9 | equal arms on the pool and node reads 3-10
0x50F60 | NONMATCHING | 17 | 9 | equal arms on the t products and the alpha 17-113
0x4FCA0 | NONMATCHING | 7 | 11 | equal arms on every per-k pointer and fade: 7-223
0x1C1060 | NONMATCHING | 15 | 10 | equal arms on texSize / next 15-194
0x1C2790 | NONMATCHING | 19 | 10 | equal arms, volatile parameter reads, order: 19-56
0x5DFD0 | NONMATCHING | 34 | 11 | the pen.x step in 11 forms 34-317 (volatile read of pen.x 63)
0x5F0A0 | NONMATCHING | 58 | 9 | the car compared first, 9 forms: 86-151; equal arms on m_colours[j] 86 gives the game's test order
0x56300 | NONMATCHING | 6 | 8 | equal arms on t / 0.5f / score 6-36
0x54D90 | NONMATCHING | 8 | 8 | equal arms on u / alpha / t 8-56, step order swapped 21
0x159E80 | NONMATCHING | 2 | 9 | equal arms on six / idx / one1 in both store orders 2-4
0x103150 | NONMATCHING | 2 | 8 | equal arms with and without the volatile reads 2-28
0x82010 | NONMATCHING | 8 | 8 | equal arms on hook / cell stores 8-192, m_2C moved 10-16
0x1C1CB0 | NONMATCHING | 8 | 9 | equal arms on c[1] / c[3] uses 8-335 (0x4E960 is its twin: not built)
0x1C2D90 | NONMATCHING | 9 | 8 | product in component / temporary / equal-arm forms 9-161 (a ninth form did not compile)
0x19A10 | NONMATCHING | 2 | 16 | a TU-local copy of UpdateBody (bool, 2 as well) with equal arms on both constants 2, other test forms 18-101
0x80BD0 | NONMATCHING | 16 | 8 | equal arms on the layer reads and stores 16-49
0x85F70 | NONMATCHING | 17 | 9 | equal arms in FeFaderBegin 17-26
0x4E450 | NONMATCHING | 35 | 8 | at.x and the FormatScoreLine argument 35-130
0x5DD40 | NONMATCHING | 31 | 9 | equal arms on the axis scale 31-140
0x8BFF0 | NONMATCHING | 33 | 8 | equal arms on the cell stores 33, orders 39-42
0xFBF50 | NONMATCHING | 15 | 5 | first Reset loop in 5 forms 15-40
0x55150, 0x73CE0, 0x828F0, 0x15F5E0, 0x1C8510 | NONMATCHING | 67, 31, 17, 22, 71 | 0 | diff or note read only, no build of their own
0x4E960, 0x15F10, 0x1C8870, 0x5AC20, 0xFA840 | not-attempted | 8, 34, 93, 79, 88 | 0 | 0x15F10 is a merge item in its own note

== New matching rules ==
1. Rule 24 addition: X in `p ? X : X` may be a plain re-read of a pointer from memory.
   0x101790: `!*((e ? peer : peer) + 0x210)`, 7 -> 0.
2. Rule 24 addition: the CONDITION counts as a use of its variables although no instruction is left. Put the value that
   must get the better register in it. 0x161DE0: `Seek(i < count ? rec[i].offset : rec[i].offset, 1)` puts count in EDI
   and rec in EBP (7 -> 0). `count`, `count > 0`, `i <= count`, `i >= count` match too; only a condition with count works.
3. A matrix copy written as four `dst->row[k] = src->row[k]` through a named pointer schedules differently from
   `*dst = *src`, CopyMatrix or `.v` copies. 0x15C130: 7 -> 0 (the last `lea`).
Limit of rule 24: in the 22 functions from 0x54700 to 0xFBF50 in the table it matched none. Where the left-over is
a store or constant-load ORDER, equal arms mostly fold without effect; they help where a register home is left.

== 0x1634A0, what is left ==
Loop 1: `i = *idx; seg = i ? *road : *road;`. Loop 2: `seg = *road; i = seg ? *idx : *idx;`: 39, loop 1 exact. In loop 2's else
arm ours has m_dist in EBP and the index in EDX, the game the reverse; with that swapped the arms' common start would merge
as in the game. `d = m_dist + i` in that arm with `(frac ? *frac : *frac) * len`: 29 (base EBP, index ESI, track kept
in EDX over the m_loops test). Equal arms with `i` or `k` as the condition in that arm mostly turn loop 1 (48-220) and
some take 0x15F5E0 from 22 to 399. Spec files: build/agent_l4c/g1.py .. g10.py.

== Checks ==
progress.py --force on camera/players, net/C_vt_003AC6E8, camera/cameratuning; tuscore --cmp: 3 gained, 0 lost.
branchmap --slack 0: no rows for the three. switchcheck (0x161DE0) SAME, constset no rows, datacheck no rows for the three.
argroles, run once per function: no crossed arguments. ai/C_vt_003A9398 (its harness includes cameratuning.cpp): 2/2 still match.
gate.py l4c: 0 errors, 0 warnings, 12 info. No progress.py run over the whole tree: the relink stands in for it.

== Behaviour differences ==
None found in the three matched functions. The unmatched ones were compared by diff only where a row above says so.

== Odd forms kept (each for a match) ==
Equal-arm ternaries in 0x15C130 (Turn), 0x101790, 0x161DE0. No volatile added.

== Split corrections, merge items, symbols.csv rows ==
None.

== Files changed ==
src/camera/players.cpp, src/net/C_vt_003AC6E8.cpp, src/camera/cameratuning.cpp (code + notes). No header, harness or config file.
