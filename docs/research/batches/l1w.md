l1w (Opus): world, traffic, game modes, app, assets, race, profile, track
1 matched / 13 worked on / 29 listed. 3 improved, 0 lost.

Whole-program link (relink l1w on build/ltcgfull_i12, trafficmodels.cpp + entitymgr.cpp replaced, --score): 3988 -> 3989, gained 0x1A3AE0, lost 0;
0x1A2B20 is 6 there too. The link was built before a comment-only edit in entitymgr.cpp.
Checks: progress --force + tuscore --cmp on both files: 1 gained, 2 better, 0 lost. branchmap --slack 0 on 0x1A3AE0, 0x1A2B20, 0x1AB820: 0 rows;
constset, argroles, switchcheck: nothing. gate l1w: 0 errors, 0 warnings. No behaviour differences found.
Changed files: src/world/trafficmodels.cpp, src/debug/entitymgr.cpp (debug/ is not in the batch's folder list; the target 0x1AB820 is in it). No headers,
no harness files, no merge items, no splits, no symbols.

Rules
1. A statement or call written once in EACH arm of a test: the compiler joins the copies but counts the variables' uses twice, which moves the
   register choice. Look for it when a diff is a pure register swap where one variable needs one more use. 0x1A3AE0: `m_stage = stage + 1` in both
   arms 44 -> 1; 0x1A2B20: AddCrashedCar in both arms 27 -> 6. No gain or worse in 0x23DE0, 0x166C90, 0x1A4710, 0x1ADD60.
2. The base / index order of `[a+b]` in a loop can follow whether neighbouring switch cases share their counter: 0x1A3AE0 1 -> 0 with one `int i`
   for cases 4 and 5 only (all cases: 2, case 5 alone: 1).
3. When a vector's stack slot is the caller's work vector in the game, pass it into the helper by reference; give other work vectors the scope of the
   block that uses them. 0x1AB820: frame 0xb4 -> 0xa4 and every slot right (one case only, so a lead rather than a rule).

Not attempted (0 builds; read only or not looked at): 0x25CC0, 0x2C640, 0x1F450, 0x19D400, 0x122830, 0x1A6A30, 0x1AE340, 0x156AB0, 0x122500, 0x167150,
0x1EFE0, 0x1C8F70, 0x1B58E0, 0x125E20, 0x126520, 0x1A20F0.

Over the 40-build limit: 0x1A2B20 (58), 0x1AB820 (95), 0x1ADD60 (43).

va | insns | status | builds | note
0x1A3AE0 | 294 | MATCH (44 -> 0) | 37 | rule 1; cases 4 and 5 share one `i`
0x1A2B20 | 395 | NONMATCHING (27 -> 6) | 58 | rule 1. Left: two instructions of one call set-up exchanged. Over the limit (it was falling)
0x1A3470 | 336 | NONMATCHING 52 | 11 | without CONV_EXPOSE(path) 77-115; the end clamp as an inline 216-280
0x23DE0 | 245 | NONMATCHING 42 | 5 | effect call or detach once per arm 108-160, `||` 68, switch 46
0x1AB820 | 773 | NONMATCHING (211 -> 183, slots and frame 0xa4 now the game's) | 95 | over the limit (it was falling). Left: near triangle's corner a in XMM0 (ours XMM2); in the loop's quad hasB in a slot and nd * 10 in ESI. The node returned from each exit gives both (soft diff behind the quad gone) but rotates EAX/ECX/EDX: 244
0x1ADD60 | 361 | NONMATCHING 110 | 43 | homes only: stream EBP / index EDI / material BP in the game, ours EDI / EBX / DI. One more use of `index` gives them: `(flags & 1) != 0` or `? 1 : 0` as Setup's mode has all homes right (soft 40) but its setcc costs more (165). Test before the index load 110-126, shared i / k 110, helpers around Setup 109-110, spin / rotate in both arms 159-166
0x1C340 | 485 | NONMATCHING 189 | 33 | `level` cleared after the id test (the game's place) gives v in EBP and the whole second loop, but the first loop then holds `any` in EBP: 226, soft 35. `any` as pointer / local / per loop / not a variable, flags / result / played / id / k shared: 226-277
0x19F560 | 531 | NONMATCHING 320 | 21 | rewritten towards the disassembly, not better: the game has one driver variable (EBX) for the whole function and `fr` in memory in both loops, in ESI behind them. One variable reloaded before the second half 322; plus the frame indexed again 350-356 but only 105-111 rows once slots are masked (189 for the kept form). Left there: driver EBX / frame EDX exchanged; the zero kept in XMM3 comes out right. Better start for a next pass than the kept body
0x1A4710 | 913 | NONMATCHING 5 | 10 | shared or function-level `k`, index forms 5; index read once per arm 53; volatile read of the LOD globals 153 (extra spill)
0x166C90 | 154 | NONMATCHING 10 | 9 | KeyLookup once per arm 47; without FlowCopy and without `rows` 7 other functions of the file lose their match
0x107950 | - | NONMATCHING 65 | 9 | clip helper's return forms 65-73
0x1A7910 | - | NONMATCHING 43 | 9 | without `dt`, g_frameTime read again: 45, soft 4 (not kept, same score class)
0x19B890 | 533 | NONMATCHING 15 | 24 | confirmed: JunctionAllClear 0x19C4A0 must count as writing XMM0 without holding an XMM instruction. With an SSE intrinsic for its (int) cast Update is 0, JunctionAllClear 116-131. An unread float parameter, casts through double / __int64 / *1.0f / +0.0f, float locals, references: 15
