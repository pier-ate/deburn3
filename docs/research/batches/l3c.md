l3c (Opus escalation, wave i): rewrites of five large HUD / camera functions

Matched 0. One large drop: 0x15C130 210 -> 26. The other four large ones did not get better; their plans and slot
tables are below. Numbers are per-function harness scores.

va | size | status | attempts | note
0x15C130 | 709 insns | NONMATCHING 210 -> 26 | ~110 | KEPT (src/camera/players.cpp). Same instruction count and frame (0x194) as the game
0x5CA10 | 825 insns | NONMATCHING 136 unchanged | ~45 | plan below
0x58F80 | - | NONMATCHING 417 unchanged | ~22 | register plan below
0x5B670 | - | NONMATCHING 291 unchanged | ~30 | slot table below
0x5C380 | 352 insns | NONMATCHING 124 unchanged | 9 | a form with score 145 has all instructions right but 2; only slots left, below
0x56DB0 | 167 insns | NONMATCHING 3 unchanged | 12 | rule 24, no effect
0x4FCA0 | 293 insns | NONMATCHING 7 unchanged | 13 | rule 24, turns the wrong loop (12-13)
0x828F0 | 167 insns | NONMATCHING 17 unchanged | 18 | rule 24 and statement forms, no effect
0x15F5E0 | 626 insns | NONMATCHING 22 unchanged | 11 | rule 24: 22-168; a volatile limit read gives 16, not kept (no match)
0xFAE00 | 501 insns | NONMATCHING 54 unchanged | 16 | rule 24 on the shared product and the top line: 54-291
0x837F0 | 454 insns | NONMATCHING 48 | 0 | diff and listing read, no build: rule 25 is NOT tested here
0x1634A0 60, 0x1C8870 93, 0x55150 67 | - | NONMATCHING | 0 | diff read only, no build
0x5AC20, 0x5F0A0 | - | not-attempted | 0 | no turns left

== 0x15C130: what was wrong (kept) ==
- `cur.row[3] += car->row[3]` is written in both m_89 arms (rule 2). `car` then outranks `out` for a callee-saved
  register (EDI / EBX) and the pose pointer is spilled, as in the game.
- Turn's angle (`UnitSignF(in) * in * in * dt * 90`) is computed inside the helper, after its first statement, not at
  the call: 210 -> 99 on its own.
- The m_74 toggle is a two-case switch; the matrix copy is a whole-struct assignment.
Left: `lea eax,[car+0x10]` two rows early in that copy, and fwd / turn in XMM4 / XMM5 (the game has XMM5 / XMM4).
Lead, not kept because it is not a match: a ternary with equal arms for the angle inside Turn (`car ? A : A`) fixes the
XMM pair and scores 7; only the lea is left then. No effect: 11 spellings of the axis address, other destination forms,
strafe / turn orders, zero variables.

== 0x5CA10: plan ==
Edit distance 40. Left: (a) the y scale has d.x as its left operand, ours the inverse (one extra movaps); (b) the loop's
dot product has axis.y on the left and accumulates the y term; (c) band 2's t1 in XMM0, ours XMM1 (0x5D70C); (d) a pad
jump at the loop head. Forms with d.x read twice give the game's 825 instructions but flip about 30 other add operands
(311). Operand order there is global state: small edits flip many rows. Zero variables, axis and determinant forms,
scalar axis, dot helpers, accessors: 136-544.

== 0x58F80: register plan of the game ==
EBX = w (read again from [ebp+8] after flags use EBX), EDI = slot (home [esp+0x24]), ESI = pos (home [0x38]).
Stack only: racer [0x1c], idx [0x20] (shared with unitText and the Lerp pointer), dict [0x28], flags [0x2c], y [0x3c],
colA [0x40], space [0x5c], colB [0x60], ellipsis [0x7c], buf in EDI and spilled to [0xbc] (this makes the frame 0xe4).
So pos > slot > w outrank racer and idx. Ours: slot ESI, w EDI, idx EBX, pos on the stack. `pos + 1` is a lea in the
inner loop's preheader. idx exposed plus `want = pos + 1` before the search gives the game's frame, score 436.

== 0x5B670: slots of the game ==
Edit distance 43, the rest is slots. a [0x18], j [0x3c], count [0x40], inv [0x50] (stored directly, stays in memory),
cols [0x60] / [0x70], offB [0x80], ang [0x90], c [0xa8], wh [0xd0]. Constants 2.0 XMM6, 1.5 XMM5, 1.0 XMM7, 0.5 XMM3
(ours has 0.5 in XMM4). offB.y is read through &spr->size; c.x = size.x * t15.
Tried: inv through Set or a constructor 329, member stores 441, exposed 565; `* 1.0f`, equal arms, size reference: none.

== 0x5C380: slots ==
`float sx = shear - s2.x;` with `CVec2(sx, s2.y)` at the first and third shadow calls: score 145, but edit distance 2
(two constant loads at 0x5C5CF swapped), 352 of 352 instructions, frame 0x154 as the game. 81 of its 91 rows are stack
slots. NOT kept, the score is worse than 124. Game slots (frame offsets, before pushes) against that form's:
  the slots first used at 0x5C633, 0x5C608, 0x5C3BB, 0x5C57A: game 0x13c, 0x138, 0x128, 0x7c; ours 0x144, 0x13c, 0x138, 0x128
  origins of strip calls 2, 3, 4, 5 (x): game 0x4c, 0x54, 0x5c, 0x64; ours 0x74, 0x6c, 0x4c, 0x54
So in the game a later call's origin lies higher, for all four; in ours the pair 2, 3 lies above the pair 4, 5.
Seven more forms (named origins, declared up front in both orders, a four-call helper): the same slots or worse.

== Small leads ==
0x4FCA0: equal arms on the first loop's arguments fix nothing at the loop end and swap two spill slots or two operands.
0x828F0: plain member writes for the list (no pointer) put `xor edi,edi` right but then EAX's reload moves (20).
0x15F5E0: equal arms or a second m_08 read at the last BlendKeys move the whole function (116-168).
0xFAE00: with both products written the same way VC computes one. Two `if (ctx->style)` in a row, each with its own
product, compute both (59), 501 instructions as the game.

New rules: none proven by a match. Evidence for rule 2 (common end in each arm changes which pointer gets the register)
and one observation: an argument computed inside a forceinline helper, after its first statement, gives another load
order and scratch rotation than the same expression at the call (0x15C130).

Split corrections: none. Merge items: none. Symbols: none. Odd or unsafe forms: none added.
Behaviour differences: none found in 0x15C130 by branchmap --slack 0, switchcheck, constset and argroles. The other
functions were not changed and not checked for this.
Files changed: src/camera/players.cpp.
Checks: players.cpp 4/5 as before, 0 lost; gate l3c 0 errors, 0 warnings. One relink, build/relink/l3c_a, against
build/ltcgfull_i12 with only players.cpp replaced: 3988 -> 3988, 0 gained, 0 lost.
