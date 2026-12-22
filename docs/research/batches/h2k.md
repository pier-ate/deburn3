Batch h2k (Opus), wave h

0 new MATCH, 8 functions improved (7 by source edits here, 0x5AC20 only by the 0x1C7710 change), 0 lost.
Attempts = scratch variants compiled (approximate), plus permuter runs where named. Size "-" = not looked up.

va | size | status (old -> new score) | attempts | note
0x5C380 | -     | NONMATCHING (351 -> 232) | ~90  | 351 -> 338 came from Draw2DTexturedStrip losing its pins (h1g), 338 -> 232 from this batch
0x5B670 | -     | NONMATCHING (720 -> 626) | ~125 | ghost offset in two statements, cosine averages in a CVec2, count-down corner loop
0x55150 | -     | NONMATCHING (147 -> 79)  | ~260 + permuter 600 s | one `origin` vector updated in place, scalar hx first; stack slots agree
0x5F0A0 | 0x3DB | NONMATCHING (122 -> 77)  | ~60 + permuter 600 s | CONV_EXPOSE of i and colour, PickEventCar stand-in register roles
0x2A720 | 0x451 | NONMATCHING (85 -> 40)   | ~130 + permuter 600 s | inlined peer slot search (FindSlotAmong)
0x54D90 | -     | NONMATCHING (29 -> 8)    | ~30 + permuter 420 s + 400 s | one `alpha` local for both blocks; left: reload order of 4 instructions
0x5DD40 | -     | NONMATCHING (120 -> 99)  | ~270 | x-first dot product, colour declared then assigned; the loop is nearly the game's
0x5AC20 | -     | NONMATCHING (700 -> 666) | 47   | all from the 0x1C7710 change; best variant here 663, not applied
0x54700 | -     | NONMATCHING (270)        | 33   | arm order inverted / switch / one shared vector: 270-332
0x2AF10 | 0x119 | NONMATCHING (90)         | ~190 | best 87-88, not applied; the constants 0 / 1 sit in EBX
0x2A180 | 0x2B1 | NONMATCHING (129)        | 20   | the four -1 registers of the message payload
0x5F7B0 | 0x353 | NONMATCHING (32)         | ~60  | separate lo/hi halves give 28 but cost 0x5F4A0 its MATCH: not applied
0x25CC0 | -     | NONMATCHING (31)         | ~110 | the tail is CScoreCombo::Post inlined, but the real call scores 58-84: not applied
0x24400, 0x29DF0, 0x2B690, 0x29140, 0x5FD30 | - | NONMATCHING (27, 21, 18, 18, 16) | 0 | diff read only, no variants
0x56DB0, 0x56570 | - | NONMATCHING (20, 23) | 0 | only the notes read
0x5CA10 | -     | NONMATCHING (823)        | 0    | not attempted

The annotations of the functions with no source change (0x54700, 0x2AF10, 0x2A180, 0x5F7B0, 0x25CC0, 0x5AC20) were NOT
updated: this table is the only record of what was tried on them.

Checks
- progress.py --force --no-map on game_010, hud/strikeout, eventrecords, gamemodes_013: no DRIFT / ERROR / WARN line.
- tuscore.py --cmp against the baselines saved before the first edit: 0 lost, 0 gained in all four TUs
  (score 0: game_010 2/8, strikeout 17/23, eventrecords 7/10, gamemodes_013 69/75).

New rules (evidence = this batch's variants; each seen in one or two functions only)
1. A vector whose stack slot the game reuses for a later by-address argument is ONE variable declared before the loop and
   updated in place, not a running scalar plus a vector built per pass (0x55150: 147 -> 128).
2. A scalar taken from the same field as a vector product is computed before the vectors (0x55150 hx: 128 -> 79).
3. A two-operand product chain on a vector is worth splitting: `g = size * grow * 0.5f; g = g * (1.0f - k);` instead of
   one expression (0x5B670: 720 -> 646 with the two set-up reorders). The scalar form of the rule is known (esc497).
4. VC factors `(x*x*a + x*b)` into `(x*a + b)*x`; the game's unfactored sum needs the square in a local and the sum in two
   statements (0x5C380: 297 -> 255 on top of the scalar ex/ey).
5. Two locals with disjoint lifetimes can be one variable in the original. The sign in 0x54D90 was the game loading the field
   into a register and multiplying by the factor, where ours multiplied the factor by memory (29 -> 8, together with
   writing the two size factors inside the products; the merge alone is 37).
6. A loop counter copied to a second slot (`mov edx,[a]; mov [b],edx`) where the game has one slot: count the original
   variable down (0x5C380 `remaining` -> `count`, 237 -> 232).
7. Expose both the loop index and the accumulator when the game stores each at every write (0x5F0A0: 118 -> 98 -> 82).
8. In a stand-in, `a - b` as the first statement puts a in EAX and b in ECX (0x5F0A0, PickEventCar).

Permuter warning
- 0x55150's 55 is WRONG CODE that passed the semantic guard: it multiplies hx by `(long long)0.5f` (= 0), drops the cosine
  factor from the drawn width and reads an uninitialised local when f >= 0.25. Not applied; do not use --apply on
  build/permuter/hud__strikeout__0x55150. The guard could reject a float literal cast to an integer type.
- 0x5F0A0's 72 needs `short best`, a type nothing in the game's code supports: not applied.

Merge items for header owners: none. No shared header was changed.
symbols.csv rows: none.
Split corrections: none.
Behaviour bugs in the source: none found.

Changed files
src/game/game_010.cpp
src/hud/strikeout.cpp
src/game/eventrecords.cpp
src/gamemodes/gamemodes_013.cpp
harness/game/eventrecords.drv.cpp   (PickEventCar stand-in body)
