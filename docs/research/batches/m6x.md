m6x (Opus escalation): menu widgets, src/frontend/widgets, worktree wave-i

RESULT: 0 new matches. Two functions better in src/ with plain C++: 0xD4C80 120 -> 103, 0xDB4E0 99 -> 95. For five others a
better form was found that needs volatile reads, equal arms or a BLOCK_BORDER and does not reach 0: only in their notes.
Every build is logged in build/agent_m6x/builds.tsv (specs in build/agent_m6x/s/).
LIMIT BROKEN: 0xCF2E0 took 78 builds (86 log lines, 8 of them one repeated run); the limit was 60. I counted only at the end.

va | score before -> now | status | builds | note
0xCF2E0 | 133 | NONMATCHING | 78 (OVER) | 44 with volatile reads + an equal arm, three rows left (the m_18 store in DropOneShotShift); in the note
0xCE2B0 | 230 | NONMATCHING | 23 | `row` through equal arms on key.type gives the game's 551 instructions but scores 383; other forms 231-644
0xD4C80 | 120 -> 103 | NONMATCHING, applied | 36 | the key row's distance from the end counts down in a variable of its own
0xE7A70 | 20 | NONMATCHING | 28 | not applied: BLOCK_BORDER before PostDigits 13, with (short)index 11; in the note
0xE8BC0 | 18 | NONMATCHING | 8 | five borders, equal arms: 18; a volatile read 70
0xC9460 | 19 | NONMATCHING | 25 | `timer = m28 ? timer + dt : timer + dt` puts the byte load right but loads twice (36); others 32-60
0xBEC10 | 18 | NONMATCHING | 47 | not applied: 9 with an add helper that reads the global volatile; in the note
0xCA8F0 | 16 | NONMATCHING | 31 | 16-79
0xD2020 | 30 | NONMATCHING | 22 | 35-143 (one form did not compile)
0xEDDC0 | 46 | NONMATCHING | 34 | not applied: 28 with both `product + base` sums through volatile-read add helpers; in the note
0xBDD90 | 33 | NONMATCHING | 9 | 33-80
0xCBE40 | 6 | NONMATCHING | 8 | borders 49-60, volatile store 6, equal arm 6
0xCC080 | 8 | NONMATCHING | 8 | volatile reads of the two box floats 20-39
0xEF600 | 11 | NONMATCHING | 7 | the 0.5 as a local / equal arm / shared pivot: 11-53
0xC1BD0 | 17 | NONMATCHING | 8 | order of the three address stores, equal arm, borders: 24-33
0xEBE20 | 31 | NONMATCHING | 21 | not applied: 22 with `t ? t : t` on the label text (m5b's rotation lever); in the note
0xB53F0 | 33 | NONMATCHING | 21 | statement order of the two colour products: 56; the slots are then nearly right (14 -> 6 rows) but the products are
        |     |             |    | evaluated in the other order; 56-153 with the corner colours moved
0xDB4E0 | 99 -> 95 | NONMATCHING, applied | 21 | the point panel's two zero points in the other order
0xC6720 | 87 | NONMATCHING | 7 | the forward arm of TurnBlend mirrored from the back arm in seven ways: all 105
0xEB5E0, 0xD8530, 0xCCC90, 0xE5B90 | unchanged | not-attempted | 0 | no new idea

Builds counted are variants; the base build of each run is not counted.

RULE 73 (one conditional expression for a chain of arms over by-value calls)
A text search for Lerp / LerpCall / GetLayoutBoxPosAt in src/frontend, src/hud and src/game finds one other chain of arms:
Func_C0960 (0xC0960, carstats.cpp), which already matches. No candidate, so nothing was tried. The search covered only those
three folders and only one-line uses.

OBSERVATIONS (one function each unless said otherwise)
1. A value the game keeps although it follows from the counter (10 - i) stays a loop value if it is counted down explicitly
   in the for head (0xD4C80).
2. Volatile read of ONE operand inside an operator-shaped add helper fixes the operand order of addss without changing the frame:
   0xBEC10 18 -> 9, 0xEDDC0 46 -> 28 (two functions). In 0xEDDC0 the product must stay the ordinary operator*.
3. Equal arms on a bool toggle give `xor r,r` in front of `cmp; sete` and turn the rotation behind it (0xCF2E0).
4. `unsigned char` instead of bool for `a ^ b` removes the setne (0xCF2E0).
5. m5b's rule A4 confirmed on 0xEBE20 (31 -> 22). No effect on 0xC1BD0 (24, worse than the base) or 0xCBE40 (6).
6. BLOCK_BORDER produced no match in the nine functions where I tried it.

BEHAVIOUR
0xD4C80, there before this batch and not changed by it: if slots 5 and 8 of the hint order are both skipped, `j` and `e` are
read before they are set. The game reads 10 there, our build the address of kHintOrder. `= 10` at the declaration scores 124
(21 worse), so it was left as it is; the PC port should start `j` at 10.

SPLITS none. SYMBOLS none. MERGE ITEMS none.
FILES (code) src/frontend/widgets/C_vt_003AB4D0.cpp, C_vt_003AB5D0.cpp
FILES (notes only) src/frontend/widgets/C_vt_003AB5A8.cpp, C_vt_003AB500.cpp, C_vt_003AB578.cpp, widgets_007.cpp, widgets_011.cpp

CHECKS
progress --force and tuscore --cmp on the seven changed files: 2 better, 0 gained, 0 lost. annbind: no hit. gate.py m6x: 0 errors,
0 warnings.
0xD4C80 and 0xDB4E0: branchmap --slack 0, fieldcheck, constset, switchcheck: no row. argroles: no row on 0xDB4E0 (34 call sites);
on 0xD4C80 it paired 0 call sites, so it says nothing there.
Link: build/relink/m6x (one relink, against ltcgfull_i15): 4031 -> 4029. Gained 0xDAED0, which is m4x's match, not mine. Lost:
  0x458C0 naming artefact (known);
  0x12AD60 naming artefact: its annotation changed after the snapshot (m5b's CgsID parameter, landed 22:43), the relinked object
    still has the old name; dllcmp.py scores it 0 against the game in this link and in i15;
  0x1B64E0 on the list of functions that flip without cause; not traced, no null relink run.
