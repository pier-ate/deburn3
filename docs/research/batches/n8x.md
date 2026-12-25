Batch n8x (Opus, 2026-12-26): 0xB0AC0, 0x4A740
Matched 1 of 2 assigned, both attempted.

va | size | before -> after | status | builds | note
0x4A740 | 1790 | 329 -> 0 | MATCH (harness and whole-program link) | 37 of 60 (33 up to the match, 4 to measure rule B) | plain C++; the game's structure read back from its stack slots and operand orders
0xB0AC0 | 599 | 32 -> 32 | NONMATCHING, source not changed | 60 of 60 | two leads refuted in a link, one new lead not tested
(builds = compiles without a link and links together, build/agent_n8x/counter.json)

Whole program: relink of build/ltcgfull_i27 with the changed file: 4,232 -> 4,234 of 4,257, 0 lost. Gained: 0x4A740 (this batch) and 0x4B4D0 (n5x's work, already in
the same file). Output build/relink/n8x/ (5.5 MB), log build/agent_n8x/relink.txt. One of the two relinks used.


0x4A740 BoostFlameDrawA: what made it match
1. The game's stack order run backwards gives 43 objects. One of them is a named two-float vector whose values get no register: the quad's second half axis `b`.
2. The four size pairs are formed first, then each is scaled in place by an inlined ScaleBy(v, spr->size). The copy of the sprite's size stands behind them
   (in front of them: 8, only the store of size.y moved).
3. Each corner's texture point is written right behind the corner. Then the four texture constants live beside a, b and the centre, and `b` is spilled as in the game.
4. a.x = cosine * half.x takes the cosine first (0x4AC44, 0x4AC51): the cosine needs a late number, so the function must not name it itself. SinOf / CosOf read it.
5. That moves all later numbers. The reference parameter of deltaA's ScaleBy must have number 7 (mod 8) for the operand order of baseC.x and deltaC.x (0x4A812, 0x4A839):
   `SinCosVecInl(ang) * scale` in one statement, and p[i] written out instead of a reference to the particle.


New rules (for ltcg-matching.md / RULES.md; I did not edit the docs, others have open changes there)
A. A function can be solved for stack slots, operand orders and register keys without a link and without /GL: compile it alone with the trace hooks (1 s, a few MB, no wait for
   memory). Tools: build/agent_n8x/pc.py (one function in its own file) and pc2.py (one function inside its own source file). Evidence: 0x4A740 went from 329 to 8 at its first link
   and to 0 at the second; for 0xB0AC0 the keys are those of the linked build (31 / 28). Not covered: prologue push order, argument passing, anything that depends on callers.
B. Where a constant is stored decides which vector is spilled: constants written right behind each corner stay alive beside the vectors, constants written after all corners do not.
   Measured on the matching form with one change each (scores without a link, where the matching form has 58):
   all texture points behind all corners 262: `b` stays in registers, the game's stores 0x4AC65 and 0x4ACCB are missing;
   behind each corner but `uvs[i].x = ..` written out instead of SetPoint 279: `b` is spilled, but the frame is 16 bytes smaller and the set-up's operand order changes; both 382.
C. If the game takes a component first although the other factor is named earlier in the function, that component is read only through an inlined function. Evidence: 0x4AC44.
   This follows from the numbering model and the matching form has it; I did not measure it on its own.
D. One local variable or reference more or less moves the number of every later reference parameter; the operand order of its loads depends on that number mod 8. Count the variables
   before trying other operand orders. Evidence: 0x4A812, 0x4A839; the reference to the particle removed, nothing else: 283 -> 65 without a link (forms k6, k7).
E. The constants of a one-case `switch` on a call's result still count as values of the block, and VC emits `dec eax; jne`. A `cmp eax,1; jne` after a call is an `if`. Evidence: 0xB0C41, form x1.
F. A struct filled in place and handed to an inlined function adds values to the block. Evidence 0xB0AC0, request block with 6 values: a struct of all six arguments 8 (key of count 35
   instead of 31), a struct of names and count 7 (key 33).


0xB0AC0: what is known now
The game's only real difference is that the names pointer is in EDI and count in EBX; ours is the other way round. Keys: count 31, pointer 28.
- Refuted: loop index and board index as values in memory only. The keys turn (29 / 30), but the links score 97, 129 and 83: the constant 0 then gets EDI in front of the page test
  (`xor edi,edi; cmp ax,di`; the game has `test ax,ax`, 0xB0B49). So both are ordinary values in the game, and MATCH_VOLATILE is no way out here.
- No change of the keys: n2x's 18 waiting loop forms, i = 0 in front of count = 0, helpers for the loop condition, the name, the pending test and the list store, gather helpers with one
  exit, constants of another type, the common test of the result, a switch on the result.
- Worse: the request as a struct or through an inlined wrapper (count 33 to 35).
Leads, not tested:
1. count is coloured first but cannot have EDI, because it is still alive when 0xB0C35 `mov edi,ebx` sets the argument. It would then take EBX and the pointer EDI, as in the game,
   with no change of the order. Look for a source in which count is used after the request.
2. By the formula the pointer also comes first if the loop's blocks weigh 3 or more instead of 2, or if the pointer's start shares a block with the loop's constants (34 to 31).
   I found no source that does either.


Merge items: none for headers or other files.
Split corrections: none. New config/symbols.csv rows: none.

Checks for 0x4A740
- progress.py render/C_vt_003AB368.cpp and tuscore.py --cmp: 26 of 27 at 0, 1 gained, 0 lost (the open one is 0x4A470, n5x's).
- relink: see above. gate.py n8x: 0 errors, 0 warnings, 2 info.
- difftest: SAME, all blocks covered, but only 61 of 127 trials could be compared.
- xcuvals --operands and datacheck: no row for this function. argroles: 1 call site, no crossed argument. annbind: no hit. switchcheck: no switch in this file.
- fieldcheck checked nothing: it only looks at functions that do not match.
Not done: no PC build and no run of the game (not part of this batch). No checks for 0xB0AC0, its source is unchanged.

Behaviour: no difference to the former source; the arithmetic, constants and call are the same, only their order and grouping changed.

Files changed: src/render/C_vt_003AB368.cpp (0x4A740; helpers SinOf and CosOf added; the vector ScaleBy moved up from DrawBoostGlow's helpers, text unchanged).
Scratch: build/agent_n8x/ (notes.md, tools, forms).
