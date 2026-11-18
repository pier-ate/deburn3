# f4b: finishing round, 5 byte-heavy near misses (fx, game, gamemodes, ai)

1 MATCH landed in src (0x17D1F0), 1 MATCH proven behind a shared-header merge item (0x19A10), 3 unchanged
with their notes extended. 0 lost in the five TUs (tuscore --cmp against the start of the batch).

## Functions

| va | size | before -> after | status | attempts | note |
|---|---|---|---|---|---|
| 0x17B0A0 | 1510 | 14 -> 14 | NONMATCHING | 20 forms (2 grids) | left: `+0x184 += g_frameTime` loads the field first (game: the global), `acc[2] += w.z` the reverse, c/t in EBX/ECX (game ECX/EBX). Declaration orders, counter forms, helpers: 14 or worse (list in the FUNCTION note) |
| 0x17D1F0 | 1430 | 18 -> 0 | MATCH | 5 forms | the fourth quad as six Fx2Vert calls in EACH arm; the set-up the game runs before the branch is VC hoisting the arms' common code |
| 0x19A10 | 1430 | 12 -> 12 in src (0 with the merge item) | NONMATCHING, MATCH proven in scratch | 28 forms (5 grids) | needs two edits of include/game/input.h (merge item 1); 3/3 of the TU match with them |
| 0x29140 | 1403 | 18 -> 18 | NONMATCHING | 11 forms (3 grids) | Add tail: the game's `movaps xmm1,xmm0; addss xmm1,[earned]` (copy + memory add) never appears together with the in-place fill add; best other form 19 |
| 0x1792F0 | 1122 | 9 -> 9 | NONMATCHING | 11 forms (2 grids) | t/t3 homes (XMM7/XMM6 in the game); the game reads t once for t2 (`movaps xmm5,xmm7; mulss xmm5,xmm5`), VC copy-propagates every source form of that |

## What worked

1. **Common code hoisted out of both arms (0x17D1F0).** The game ran the v[0] / v[2] vertex set-up before
   `cmp mode, 2` with the p[3] temporary in XMM3 while XMM2 stayed free. Writing those two vertices before the
   `if` (the old draft) gives the hoisted position but lets the temporary take XMM2. Writing all six
   vertices in each arm, v[0]..v[5] in order, makes VC hoist the two identical ones itself; the hoisted
   temporaries are then allocated against the arms' 0.5f (XMM2), which is the game's register choice and store
   interleave. Signature to look for: code in front of a branch that uses a register one higher than
   needed, and a store both arms need (`v[3].u = 1.0f` here) already sitting before the `jne`.
   No helper call added or removed (Fx2Vert is `__forceinline`).

2. **A bool helper layer inside a bounds-checked getter (0x19A10, scratch).** The game lays the getter out as
   `jl zero; cmp; jl load; zero: ..; jmp; load:` (the zero arm first). Every direct form of the test
   (`&&`, `||`, ternary, nested ifs) gives `jl zero; jge zero; load; jmp; zero:`. A separate bool helper,
   `bool Valid(int i) const { return i >= 0 && i < N; }` used as `if (!Valid(i)) return 0.0f; return
   value[i];`, gives the game's layout (12 -> 2). An `Invalid()` helper with `||` gives the same code.

3. **A float the game reads from a TU const object, not a literal, decides the order of hoisted constant
   loads (0x19A10, scratch).** The tail block loads three constants in front of four inlined bodies; the
   game's order is 0.67, 0.01, 0.03, ours 0.01, 0.67, 0.03 with the same registers. The game reads 0.67
   from 0x384150 and 0.03 from 0x384148, six const floats that sit next to g_menuButtons (0x384148
   0.03, 0x38414C 0.01, 0x384150 0.67, 0x384154 0.2, 0x384158 0.4, 0x38415C 0.9), and 0.01 from 0x3A7ED8.
   With `timer = g_k384150` (an `extern const float` defined in another object) the order is the game's
   (2 -> 0). 0.01 has to stay a literal (g_k3A7ED8 for it: 2); 0.03 matches as an object or a literal.
   The harness masks addresses, so a literal and an object look the same in a diff: when the only rows
   left are a constant-load order, check which addresses the game reads (`tools/constset.py --tunables`
   covers .data; these are .rdata objects next to the TU's own tables).

## What did not work (details in each FUNCTION note)

- 0x17B0A0: the operand order of three `field += global` adds and the EBX/ECX pair follow VC's temporary
  numbering; 20 more plausible forms (declaration positions, counter variables, counter load/store forms,
  small helpers) all 14 or worse. Only dead temporaries moved it in earlier rounds.
- 0x29140: 11 more forms of the inlined CBoostBar::Add tail; the two forms that give the in-place fill add,
  the compare and the store order (19) differ only in earned = `movss xmm1,[earned]; addss xmm1,xmm0`.
- 0x1792F0: the game's `mulss xmm5,xmm5` (t read once) would lower t's reference count, which fits its
  later register, but no source form survives copy propagation (in-place square, by-value Sq helper,
  reference-out helper, t kept in memory through the clamp's asm, `const float &t`).

## Merge items

1. **include/game/input.h (0x19A10 CMenuInput::Update 12 -> MATCH, 1430 bytes).** Three edits:
   - replace `float Get(int i) const { if (i >= 0 && i < kPadNumButtons) return value[i]; return 0.0f; }` with
     `bool  Valid(int i) const { return i >= 0 && i < kPadNumButtons; }` and
     `float Get(int i) const { if (!Valid(i)) return 0.0f; return value[i]; }`
   - above `struct CPadRepeat`: `extern const float g_k384150;           // 0x00384150 0.67f`
     (or in include/core/rdataconst.h with the other g_k objects)
   - in `CPadRepeat::UpdateBody`: `timer = 0.67f;` -> `timer = g_k384150;`
   The edited header is at build/agent_f4b/inc/game/input.h. harness/game/game_009.consts.cpp (added in this
   batch, unused until the merge) defines g_k384148 / g_k384150 for the harness.
   Evidence: harness build of game_009 with the scratch header ahead of include/ on the include path: 3/3
   (0x198E0, 0x19900, 0x19A10). The 16 other src TUs that use Get / Value / Down / PressValue were built
   the same way (scratch TU copies, their own build dirs): app_003 6/6, app_004 1/1, app_005 4/4, app_006
   2/2, boottask, vehicleaudio, cg1/input/pad 11/11, C_vt_003ABE14 12/12, C_vt_003ABF1C, screens_014 5/5,
   screens_017, screens_019, game_001 7/7, gamemodes_007, playercarrumble, vehiclemodel: no function that is
   MATCH in build/progress.json differs (scores of their NONMATCHING functions were not compared).
   For the full link: `Valid` is a new plain in-class inline (it expands inline in every harness build
   above; check that ltcgfull does not keep it as a call), and g_k384150 needs its object in the link
   (the g_k<hex> placeholder convention of include/core/rdataconst.h). After the merge, update the
   0x19A10 FUNCTION note (drop NONMATCHING) and re-run progress on the TUs above.
2. **RULES.md (f4)**, one line: "Set-up code in front of a branch whose temporaries skip a register = the
   source has it in BOTH arms and VC hoisted it (0x17D1F0 18 -> MATCH: six Fx2Vert calls per arm). A
   bounds-checked getter whose zero arm comes first = a bool `Valid(i)` helper under it (0x19A10 12 -> 2).
   An order of hoisted constant loads that no source form moves: check whether the game reads one of them
   from a const object next to the TU's tables instead of the pool (0x19A10: `timer = g_k384150`, 2 -> 0)."
3. ltcg-matching.md: the three items of "What worked" as a section "f4b: hoisted arms, getter helper layer,
   const objects and load order".

## Proposed config/symbols.csv rows

0x00384148,g_k384148,data,,high,f4b,const float 0.03f (pad repeat press threshold; read by 0x19900 and 0x19A10)
0x00384150,g_k384150,data,,high,f4b,const float 0.67f (pad repeat first delay; read by 0x19900 and 0x19A10)

## Helper calls added or removed

None in src. Merge item 1 adds the inline helper `CPadDevice::Valid` (no call expected) and a reference to
the data object g_k384150.

## Files changed

- src/fx/C_vt_003B122C.cpp (0x17D1F0 body + note)
- src/fx/fx_001.cpp, src/game/game_009.cpp, src/gamemodes/gamemodes_013.cpp, src/ai/ai_016.cpp (FUNCTION
  notes only)
- harness/game/game_009.consts.cpp (new; data for merge item 1, neutral now: game_009 still 2/3, score 12)
- scratch: build/agent_f4b/ (variant bodies, generators, the edited header copy, logs)

## Follow-ups

- Other getters / accessors with a zero arm laid out first: try the bool-helper layer (item 2).
- Near misses whose only rows are a constant-load order or `!i` pool rows: compare the addresses the game
  reads with the LTCG pool range (0x3B1684-0x3B2354); a read from outside it is a named const object.
- 0x17B0A0 and 0x29140 are the same class of problem (operand order of a commutative add over a field and
  a register value); a rule for it would close both.
