m1c (Opus escalation, wave i): HUD, menu screens, game state, network. STATUS: complete

0 matched, 2 improved, 16 tried of 22 assigned (6 not attempted).

va | status | before -> now | builds | note
0x000828F0 | NONMATCHING | 17 -> 2 | ~80 | KEPT. count is a plain int whose last store (= 3) alone is volatile. Left: the first title in EAX (ours EDX), two rows. Over the 60 limit (about 65 of the builds came after the fall to 2, none moved it)
0x000759F0 | NONMATCHING | 43 -> 27 | ~105 | KEPT. rule 27 on `score` (volatile store for CONV_EXPOSE), the name's format string read in the call. Over the limit, score falling. Left: count EAX / ECX; `cmp [slot],eax`. No gain in the whole-program link (41 before and after)
0x0005F0A0 | NONMATCHING | 58 | ~103 | over the limit. A structure at 63 has every slot, i / slot in EBP / EDI and the game's test order; not kept (63 > 58); described at the function
0x00055150 | NONMATCHING | 67 | ~50 | volatile store of h.x * Cos(a) 49, plus a volatile read of ctx->count 41; not kept (no match)
0x001634A0 | NONMATCHING | 60 | ~40 | see "0x1634A0" below
0x00073CE0 | NONMATCHING | 31 | ~34 | `t = (count - 1) * slide; y = t * pitch + ..` 29, not applied (more masked rows: 32)
0x001C8870 | NONMATCHING | 93 | ~25 | offset.y read early / volatile, sy / ty placement, equal arms, `tx += Dot`: 93-176
0x001C8510 | NONMATCHING | 71 | 20 | y0 / y1 by volatile stores, clamps left, right, top, bottom: 56, both spilled as in the game; not kept (no match)
0x0015F5E0 | NONMATCHING | 22 | 19 | equal arms / locals at the last BlendKeys 22-224; volatile read of g_camAimLimit 16, not kept (no match)
0x00015F10 | NONMATCHING | 34 | 9 | one real row, the rest jump offsets; merge item below
0x0004E960 | NONMATCHING | 8 | 14 | the c[1] / c[3] pointer tie: two equal-arm forms 8, the rest 14-394
0x000FA840 | NONMATCHING | 88 | 24 | store order of q[4] / q[5] and midpoints 88-243; equal arms 88-94
0x0005AC20 | NONMATCHING | 79 | 16 | the rotated vectors written out, axis order, equal arms: 79-113
0x00058F80 | NONMATCHING | 417 | 23 | rule 27 on `r`: 430-433. idx exposed + `want = pos + 1` 436 with the game's frame 0xe4
0x0005CA10 | NONMATCHING | 136 | 16 | dot product, axis scale and band 2 forms: 136-279
0x0005B670 | NONMATCHING | 291 | 11 | inv.x / inv.y by volatile stores: 730 of 730 instructions (736 now) but score 375; `c` by volatile stores 288. Not kept
0x0005C380 0x000837F0 0x0008BFF0 0x0005DFD0 0x0005DD40 0x0004E450 | not-attempted | 124 48 33 34 31 35 | 0 | out of turns (group 4)

== 0x1634A0 ==
On top of l4c's recipe (loop 1 exact, 29), the else arm through a float pointer (`const float *p = &m_dist[i].m_cum;
len = *p - p[-2];`) gives 38 with 122 of 122 instructions and the game's hoisted m_dist load. m_track then stays in EDX
and is not read again at the m_loops test, where the game reads it again. Base / index are EBP / ESI, the game's EDX /
EBP. A volatile reload of m_track gives 126 / 44. The other else-arm forms give 38-237, and some push 0x15F5E0 to 399.

== Observations (none proven by a match, so not rules) ==
- Rule 27 also helps a scalar spilled across a call: the volatile dead store instead of CONV_EXPOSE lets later vectors
  share the slot (0x759F0 43 -> 27, together with the format string read in the call).
- When every write of a spilled local is volatile and the code is too heavy, try only the LAST store: 0x828F0 with all
  three stores volatile 59, the last two 116, the last one alone 2 (the old `volatile int` declaration 17).
- An equal-arm ternary on the second half of a 64-bit compare stops the loop-invariant hoist of the first half
  (0x5F0A0 119 -> 63).
- An equal-arm ternary whose arms are plain locals folds with no effect; arms that read memory through a pointer change
  the allocation (0x5AC20, 0x4E960, 0xFA840: mostly for the worse).

== Behaviour differences ==
None found. 0x828F0 and 0x759F0: branchmap --slack 0, switchcheck, constset, argroles and fieldcheck give 0 rows. The
functions whose code did not change were not checked for this.

== Odd forms kept (rule 9 exceptions, for review) ==
Neither function matches. Each volatile replaces an older odd form:
- 0x828F0: `*(volatile int *)&count = 3;` for the `volatile int count` declaration.
- 0x759F0: `*(MATCH_VOLATILE int *)&score = ...` for CONV_EXPOSE(score).
Both are plain C++ stores with defined values, so the PC port needs no guard.

== Merge items ==
- 0x15F10 (header owner of game/savegame.h): the record 0x44CB20 and g_profile (+0x49C) as one object, e.g.
  struct { SProfileRecord rec; SProfileRecord *current; } with `#define g_profile g_profileState.current` so the 51
  users stay as they are. NOT TRIED; the only evidence is that `rec` exposed scores 7.
Split corrections: none. Symbols: none.

== Files changed ==
src/frontend/screens/screens_008.cpp (0x759F0), src/frontend/screens/C_vt_003ABFD4.cpp (0x828F0).
Notes only: src/game/eventrecords.cpp, src/hud/strikeout.cpp, src/cg1/render2d/render2d_006.cpp.
No header and no harness file changed.

== Checks ==
progress.py --force and tuscore.py --cmp for the five files: 0 lost, 0x759F0 43 -> 27, 0x828F0 17 -> 2.
gate.py m1c: 0 errors, 0 warnings.
Whole-program relink (one, build/relink/m1c_a, screens_008 + C_vt_003ABFD4 on build/ltcgfull_i13): 4001 -> 4001, 0 gained,
0 lost. In the link 0x828F0 goes 17 -> 2, but 0x759F0 stays at 41: its gain (43 -> 27) shows only in the harness.
