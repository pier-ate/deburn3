t6x (Opus escalation, 2026-12-25): the last two tie-breaks of C2.Dll (reload order, mulps destination), then open functions. STATUS: done.
1 MATCH, both tie-breaks traced, 1 new tool. 5 of 15 functions worked on; 10 not reached (listed below).

va | before -> after | status | builds | note
0x12A210 | 2 -> 0 | MATCH | 32 | src/physics/physics_002.cpp; rule 2
0xD6D20 | 2 -> 2 | NONMATCHING (source belongs to m35x, nothing edited) | about 24 | tie-break traced (rule 1), source form not found; LEAD D
0x4FCA0 | 7 -> 7 | NONMATCHING, no src edit | 28 | cause traced (rule 3); no source form moves it; LEAD A
0x4B4D0 | 159 -> 159 | NONMATCHING, no src edit | about 32 | LEAD B: the double `halfH * scale.y` without a volatile
0x12FEE0 | 6 -> 6 | NONMATCHING | 0 | read only: t1x's analysis stands, about 100 forms already tried, I saw no plausible new one
0x25CC0 | 18 -> 18 | NONMATCHING | 0 | scratchorder only: 11 temporaries, one differing row, the game's `mov edx,eax` copy in front of the `*last` store. No form tried
0x16D420, 0x4A740, 0x48C00, 0x11C7C0, 0x11D460, 0x18F060, 0x195DD0, 0x58F80, 0x5B670 | unchanged | not attempted | 0 | only their notes read (0x195DD0: also its source)
The harness callee checks (unresaudit, standinaudit, ptrescape) were not run for 0x4FCA0 and 0x4B4D0.

RULE 1, RELOAD ORDER (new tool tools/reloadorder.py; read from the running C2.Dll; explains rule 200):
  a. Every live range has a number: constants first (one per value and size), then variables in the order of their SYMBOL NUMBERS (named locals, then locals of inlined
     helpers, then the optimiser's temporaries).
  b. A value that gets no register gives its number back to a free list, LAST IN FIRST OUT (push 0x10784D3B, pop 0x1077C10F). At the end of a colouring round
     the dropped values (mostly constants that become immediates) are freed in ascending order.
  c. The spilled variables are split in ascending order; every piece pops one number. So inside one batch the numbers come out DESCENDING: earlier symbol = higher number.
  d. Reloads put at one spot (behind a call, at a loop's exit) are inserted in ascending order of the pieces' numbers; the scheduler keeps that order on equal priority.
  So two reloads of one batch stand in the REVERSE order of their symbol numbers, unless a border between two groups of freed numbers lies between them.
  What moves it: the variable's symbol number (a local of an inlined helper is numbered behind the function's own locals), and the NUMBER of dropped constants.
  Evidence: 0xD6D20 only. The rule explains its order; it has not yet produced a MATCH.

RULE 2, WHICH OPERAND mulps WRITES INTO (0x12A210 2 -> 0; one function):
  The product goes to the operand whose web it shares. A NAMED product (`CVec4 r; r.v = _mm_mul_ps(a, b);`) is a web merged with its first operand. A product written
  inside the larger expression (`_mm_add_ps(a.v, _mm_mul_ps(b.v, _mm_load1_ps(&t)))`) is a single-use temporary and stays in the row's register.
  Side effect: the block has one XMM web fewer, which lowers N in t2x's key (weight * N * saving) and can exchange constants far away (here 1.0 key 37 against 0.0 key 36:
  57 rows). A plain copy (`CVec4 out = end;`) brings the web back. Method: regorder.py --blocks on both copies, compare the block's webs.

RULE 3, REGISTERS OF SPLIT `add [slot], k` (0x4FCA0; no MATCH from it yet):
  A spilled value that is read, changed and written back in one row gets its register from a ring of its own (0x10785179, list 0x108A9738, position 0x108B022C), not from the
  colouring and not from the scratch ring. Order EAX ECX EDX ESI EDI EBX; it starts at EAX in EVERY BLOCK, walks the block BACKWARDS, and skips registers busy there.
  So the register tells the row's place from the block's end, counted in ring picks. Trace: build/agent_t6x/memring.py (scratch, not a repo tool).

LEAD A (0x4FCA0): by rule 3 the game steps the `pos[k]` row offset (+0x20) BEFORE the polygon pointer (+5) in the first loop, and in the second loop before the fade pointer
  (+4). Ours steps it after them. Reading fade through a reference moves the fade pointer (7 -> 31-46). These did not move the offset in front: declaration order
  of poly / corners / uvs, flat or struct arrays, polygons through a pointer (7-38, one struct for pos and uv 186). Declaring any extra pointer or reference in the function
  also swaps the operands of the vertex products (+24 rows), so read those scores without them.
LEAD B (0x4B4D0): `pip.y = halfH; pip.y *= scale.y;` next to a plain `h.y = halfH * scale.y;` keeps both products (VC does not merge a product built by op= with a plain one):
  no volatile needed. Whole function 341-352, because pip as two scalars makes the frame 16 bytes too small (0x124 for 0x134: `col` lands at +0x60, the game's at +0xA0).
  That frame is the thing to solve first. One variable for sprd and pip (both at [esp+0x20] in the game) restores 0x134 but pip then stays in memory in the pip loop: 215-251.
  With pip built whole in a block (`CVec2 c(..); c.x *= ..; c.y *= ..; pip = c;`) 159 as before, 77 rows with the stack offsets masked.
LEAD D (0xD6D20, for m35x): n (pops 61) and the class count (pops 2) are the first and the 13th split variable of one batch; the game needs n's number LOWER.
  With the event loop in an inlined helper `static __forceinline bool NextEvent(CB3SatNavComponent &w, int &out) { for (int n = w.Field700(); ..) .. out = n; return true; }`
  (score 2, same code) n pops 14 (9th), the count still 2. The border of the free list is then ONE place away: one dropped constant fewer (0, 1, 0x49, 7, 8, 0x5F, -1, 3, 2
  are the nine in that group), or one more spilled variable in front of n, would give n 9 and count 12 = the game's order. A named count, a db local, pointer walks 22-147.

CHECKS
  progress.py physics/physics_002.cpp built; tuscore --cmp 56 of 58, 1 gained, 0 lost. No full progress.py run.
  padscan 0x12A210: 0 at 8 of 8 pads tried (every 8th of 64). difftest: SAME, 400 of 400, cover 99%.
  xcuvals --operands physics_002: 1 TU, no rows. argroles: nothing over 7 paired call sites. annbind clean. gate t6x 0 errors, 0 warnings.
  Say nothing about 0x12A210: fieldcheck (0 functions checked, it skips MATCHes) and switchcheck (no switch in the function).
  relink t6x_a on ltcgfull_i21 (1 of 2 used), physics_002 replaced: gained 0x12A210. The total prints 4160 -> 4159 with 0x6FDA0 and 0x7A1C0 "lost". Both are the renamed
    annotations (Slot1 -> Slot0, b3x): the snapshot's objects still say Slot1, and scored under that name in my link both are 0. No real loss.
  reloadorder.py: checked against 0xD6D20 only; it has no test file.

BEHAVIOUR: no change intended (0x12A210: same arithmetic, one extra local copy).

MERGE ITEMS
  docs/RULES.md, one line: "Two reloads side by side in the wrong order: tools/reloadorder.py (reverse symbol order within a split batch). mulps / mulss writes into the wrong
    operand: a named product takes its first operand's register, a product inside the larger expression stays in the row's (0x12A210)." The mulss half is t4x's rule, not measured here.
  docs/research/ltcg-matching.md, new section "t6x: reload order and the destination of mulps" = rules 1-3 above (the tool's docstring cites "t6x"), then docsplit.py.
  Rule 200 (i_rules_late.md): its explanation is replaced by rule 1.
  CLAUDE.md command line: python tools/reloadorder.py 0x<va> [--src COPY] [--rows A B] [--block N] [--hist]   # (t6x) order of reloads: split batches and the live-range numbers' free list
  m35x: LEAD D. The next ltcgfull snapshot clears the two false "lost" rows.

FILES CHANGED (hunks marked t6x)
  src/physics/physics_002.cpp   AddScaled for ScaleVecSplatFirst, the `out` copy, the note of 0x12A210
  tools/reloadorder.py          new
  tools/slotorder.py            B3_TRACE_OUT chooses the build folder, so two traces of one TU do not share objects
  symbols.csv, shared headers, harness: nothing. No split corrections, no new symbol rows.
