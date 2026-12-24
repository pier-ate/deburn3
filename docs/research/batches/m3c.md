m3c (Opus escalation, wave i): unkept almost-there forms. STATUS: done
0 new MATCH in src/, 1 MATCH ready behind a merge item (0x19A10, 1,430 bytes). 0 lost in the harness. Only FUNCTION notes changed in src/.

va | size | status | attempts | note
0x00019A10 | 1430 | NONMATCHING 2 -> MATCH with merge item 1 | 4 | see the merge item; also MATCH in the link (build/relink/m3c_a)
0x001B58E0 | - | NONMATCHING 47 unchanged | ~280 | best 14 / 18 / 35, not kept. FAR OVER the 60-build limit (the score fell 47 38 29 16 14 first; the last ~110 builds gained nothing)
0x000FBF50 | - | NONMATCHING 15 unchanged | 34 | 6 / 2 again, `or eax,-1` never moves in front of the first flags store
0x00080BD0 | - | NONMATCHING 16 unchanged | 34 | best 6 again; no note added
0x000828F0 | - | NONMATCHING 2 unchanged | 26 | 2-112; no note added
0x00050F60 | - | NONMATCHING 17 unchanged | 26 | best 12 again
0x0004E450 | - | NONMATCHING 35 unchanged | 25 | 29 again; the late add esp,8 is in the link (33) too
0x001C8510 | - | NONMATCHING 71 unchanged | 34 | 56 again; 66 with 98/98 instructions
0x00055150 | - | NONMATCHING 67 unchanged | 38 | 41 again (the volatile read of ctx->count must be the one into n)
0x000759F0 | - | NONMATCHING 27 unchanged | 38 | 35 with 194/194 instructions, ESI/EDI swapped; link question answered below
0x001B33A0 | - | NONMATCHING 10 unchanged | 19 | 10-77
0x00054D90 | - | NONMATCHING 8 unchanged | 17 | 8-80
0x001B6E10 | - | NONMATCHING 12 unchanged | 13 | 12-94; no note added
0x00103150 | - | NONMATCHING 2 unchanged | 12 | 2-75
0x00102610 | - | NONMATCHING 6 unchanged | 12 | 6-52
0x00056DB0 | - | NONMATCHING 3 unchanged | 13 | 3-37; no note added
0x001C8F70 | - | NONMATCHING 8 unchanged | 9 | 8-26; two forms with MATCH_VOLATILE did not compile there and were not redone; no note added
0x00054700 | - | NONMATCHING 13 unchanged | 3 | only the constants-as-objects test (13); slots game <- ours: flag byte 0x29 <- 0x25, 0x28 <- 0x24, row 0x24 <- 0x14
0x00056300, 0x0004FCA0, 0x0004E960 | - | NONMATCHING 6 / 7 / 8 unchanged | 2 / 1 / 1 | only the constants-as-objects test: 6 / 7 / 28
0x00015F10, 0x0015F5E0, 0x00073CE0, 0x00082010, 0x001C1CB0 | - | not attempted (diff read, no build) | 0 | 0x15F10 has the one row in harness and link alike
0x001634A0, 0x0005F0A0, 0x001C1060, 0x0007C060, 0x001B2F90, 0x00085F70, 0x001C2790 | - | not attempted | 0 | turns went to 0x1B58E0

MERGE ITEMS
1. include/game/input.h, CPadRepeat::UpdateBody (0x19A10 2 -> MATCH). The body edit is outside "added declarations only", so not made.
   Ready file: build/agent_m3c/inc_tp_input.h (= input.h with a and b).
   a. `last < 0.03f && value >= 0.03f`  ->  `last < g_k384148 && value >= g_k384148`
   b. `timer = 0.67f;`                  ->  `timer = g_k384150;`
   c. declare above struct CPadRepeat (or in core/rdataconst.h and include that):
        extern const float g_k384148;   // 0x00384148  0.03f
        extern const float g_k384150;   // 0x00384150  0.67f
   Then drop NONMATCHING from the 0x19A10 note and re-run progress on game_009.
   Why this is not a trick: 0x384148-0x38415C hold 0.03 0.01 0.67 0.2 0.4 0.9, exactly six constants of UpdateBody, in a row next to
   g_menuButtons (0x384168) and outside the float pool; the game reads 0x384148 / 0x384150 in 0x19900 and 0x19A10. That is the rule of
   core/rdataconst.h. b alone is enough for the match; a is the same evidence. 0.01 is read from 0x3A7ED8 and stays a literal.
   f4b proposed the same edit; h15c left it as "a duplicate-constant symbol". Only src/game/game_009.cpp uses UpdateBody (grep);
   harness/game/game_009.consts.cpp already defines both objects; both are in config/symbols.csv.

LINK (1 relink used, build/relink/m3c_a, scratch game_009 against ltcgfull_i13)
gained 0x19A10; listed as lost 0x5FD30, 0xB4B10, 0x19F1C0. Probably none comes from the edit, but I did not run a null relink:
0xB4B10 is on the known flip list; 0x5FD30 also differs in 7 earlier relinks (l1v_a l1x_a l2s_a l1a_a l2w_a l3c_a l2a_a) that did not have the edit;
0x19F1C0 is `not emitted` in m2c_a, m1p_a, m1x_a and m2v_a too. Propose adding 0x5FD30 to the flip list.
The run's total 4,002 counts game_009 twice (src row and scratch row): do not use it as a total.

0x759F0, why the link has 41: the same rows as the harness's 27 differ, plus the place of one `movss [cell],xmm1; movss xmm1,[const]` pair among
the 0x467980 cell stores and the scratch rotation going on for one more call. Not a separate source problem.

0x1B58E0, the forms (on the src body; all 162 instructions, no volatile)
 14: `m_pending += m_lastFrames;`  `__int64 d = this ? now - m_lastCount.QuadPart : now - m_lastCount.QuadPart; AddTo(m_accum, d);`
     `behind = m_accum - m_stepTicks * m_pending;`  Left: last.hi in EBP for EDX, accum.hi loaded early.
 35: the same with m_lastCount read into a local first: only EBX <-> EDI.
 18: 35 plus equal arms on `behind - m_maxBehind + m_stepTicks - 1`: EBX / EDI right, the scratch registers of that expression rotate.

RULE LEADS
- (no match behind it) Equal arms on a 64-bit difference kept in a local, added through an inlined reference helper, give register add / adc,
  the store and a re-read of the next member (0x1B58E0 47 -> 14).
- (0x19A10) Two constant loads in the other order: look at the addresses the game reads. Outside the pool (0x3B1684-0x3B2354) and beside the
  TU's own table = a named const object of the source. For the shared 0x3A.... objects it gave nothing in 9 assigned functions
  (0x4E960, 0x4E450 and 0x54D90 got worse), nor in 0x837F0, which was not on my list and got into the loop by mistake (scratch builds only).
  build/agent_m3c/poolscan.txt lists 131 NONMATCHING functions with such reads; the rest is not tested.

BEHAVIOUR DIFFERENCES: none found. branchmap, constset, switchcheck and argroles were NOT run: no code changed in src/.
CHECKS: progress --force and tuscore --cmp on the 10 TUs with changed notes: 0 changed, 0 lost. gate.py m3c: 0 errors, 0 warnings.
SYMBOLS: none. SPLITS: none.
