m1b (Opus): scoring, then large rendering functions. Worktree D:/Projects/b3-alloc.
STATUS: finished. 1 new MATCH (0x1987A0, also in the link), 0x41EC0 79 -> 62, 0 lost.
13 functions built, 4 not (0x1935F0 and 0x195DD0 read only; 0x48C00 only its source and note read; 0x453F0 only its two rows read)
and 0x2F650 only its source and note read. Build counts marked ~ are approximate.

va | result | builds | note
0x1987A0 TradingPaintImpl | MATCH 26 -> 0 | ~72 (over the cap, it was falling) | rule 1: kind's first store and the bonus read of points volatile, no CONV_EXPOSE
0x198E60 Func_198E60 | NONMATCHING 9 (7 reachable, not landed) | ~95 (over the cap: 76 -> 31 -> 19 -> 7) | equal-arm ternary on
  `src`, volatile +0x500 store, volatile +0x80 read, then ++(+0x68): one row block left, the +0x68 load ahead of the +0x500 store and
  src in EDX. build/agent_m1b/c7.py label q4
0x192EA0 CB3Score::Prepare | NONMATCHING 7 | 31 | ternaries and volatile reads on every step of the last split read: 7-20
0x194A80 DetectNonSlamTakedowns | NONMATCHING 8 | 48 | volatile reads in the game's order 8-30; the [edi+ecx] row never moves
0x1935F0 ScoreUpdate | NONMATCHING 3 | 0 | same [iv+invariant] row as 0x194A80; ~500 loop forms already logged
0x195DD0 DetectNormalNearMiss | NONMATCHING 407 | 0 | not attempted, diff read only (~900 climbed forms in its note)
0x41EC0 FeViewPassB | NONMATCHING 79 -> 62 | ~100 (over the cap) | rule 2. Instructions agree apart from one branch target; each slot
  holds the same set of values as in the game; only the slot order is left
0x41480 FeViewPassA | NONMATCHING 9 | 13 | rule 2 on lx0 / rx0 / w / h and on the tap expressions: no move
0xF9CE0 DrawFeTextSprite | NONMATCHING 262 | ~40 | corner store orders 263-479, 0x20 arm's products through loads / ternaries 268-442, zero assigned 262-478
0x4A740 BoostFlameDrawA | NONMATCHING 329 | 34 | set-up as in the game (build/agent_m1b/i1.py label o8, 394): the set-up block is then nearer the game's,
  `oldest` lives in memory; the frame is 16 bytes too small, which costs 91 slot rows. o8 may be the better start for the next try
0x48C00 BoostFlameEdge | NONMATCHING 463 | 0 | NOT ATTEMPTED although it was in part 2: no builds, no slot table made
0x461C0 DrawScreenBlur | NONMATCHING 59 | 10 | `left` read early, then read back through volatile: 42 (known from l1b, one reload and one store
  too many, not a match, so not kept); in the taps' calls 151-966
0x488A0 BoostFlameFrame | NONMATCHING 62 | 11 | corner components in locals before k 233-264, k after ctr 119, k written out in both lines 88
0x183140 FxGlassSpray | NONMATCHING 6 | 10 | load intrinsics 74-113, equal-arm ternaries 130 (and they changed other functions), scale before base 6
0x453F0 DrawScrapes | NONMATCHING 2 | 0 | the two SIB rows [list + offset]; ~57 forms already logged, nothing new to try
0x2F650 RenderLoadingFrame | NONMATCHING 74 | 0 | not attempted

RULES
1. A value the game SPILLS (not a memory variable): read it back once through volatile (`flag ? *(MATCH_VOLATILE int *)&v + k : v`)
   instead of CONV_EXPOSE(v), and give a second spilled value a volatile first store. Loads that the game does first go into locals
   first (0x1987A0: exposed 26, volatile store of both 6, volatile read of points + volatile store of kind 0).
   The volatile store of the value itself is scheduled one place too early; the read-back is what lets VC place the store.
   One case only. It did not carry over to 0x461C0 (42, then stuck).
2. ONE VARIABLE FOR BOTH ARMS. When two arms of an if each compute the same few values (0x41EC0: iu, u0, x1), and in the game the
   slot of such a value is the same in both arms but ours differ, declare them once in front of the if. Declare all of them: one
   alone made it worse (99-357), the three together 62. build/agent_m1b/slots.py prints game slot against our slot per value.
   One case only; no effect on 0x41480.

CHANGED FILES
src/score/score.cpp: 0x1987A0 body; notes of 0x198E60, 0x192EA0, 0x194A80
src/render/water.cpp: 0x41EC0 body; note of 0x41480
notes only: src/frontend/render/render_010.cpp, src/render/C_vt_003AB368.cpp (0x4A740, 0x488A0), src/render/render_023.cpp
No notes added in the source for 0x183140 (its forms are listed above only).

CHECKS
tuscore --cmp on the five changed TUs against the baselines: score.cpp 1 gained 0 lost (68/73), water.cpp 0x41EC0 better, 0 lost (18/20),
  render_010, C_vt_003AB368 (0x4AE40 included) and render_023 unchanged.
Relink 1 of 2 on ltcgfull_i13 with score.cpp and water.cpp (build/relink/m1b): 4001 -> 4002, gained 0x1987A0, lost 0; 0x41EC0 is 62 there too.
  The three files with changed notes only were not in that link.
branchmap --slack 0, argroles and switchcheck on 0x1987A0 and 0x41EC0: no rows. constset lists 0.53125 for 0x41EC0: false alarm, the game
  and ours each read it 8 times (the game's copy is at 0x35BEE0 in the D3D section). annbind on src/score and src/render: no hits.
Behaviour differences found: none in 0x1987A0 and 0x41EC0. The other functions were not checked for this.

MERGE ITEMS: none. SPLIT CORRECTIONS: none. SYMBOLS: none.
