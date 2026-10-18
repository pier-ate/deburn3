# Matching checklist (short sessions, small models)

Goal: make one function's compiled code identical to the original Xbox binary. MSVC 7.1, /O2 /GL, linked with
/LTCG: a function's code depends on its callers, its callees and how they are declared, not only on its own body.
The full rule sheet is docs/RULES.md; this page is the part a short session needs.

## Hard rules

- Edit files only with the Edit and Write tools. Never write files through the shell.
- No single tool call may block longer than 4 minutes. Never run git except read-only status/diff. Never commit.
- Stay inside the session's TU (src/<tu>.cpp) and its harness files (harness/<tu>.*.cpp).
- No `__asm`, no naked functions. `volatile` only as `MATCH_VOLATILE` when it is the only form that matches, with a
  comment listing what else was tried.
- Never lose a MATCH: the check after your session rebuilds the TU; a function that matched before must still match.
- Never change what the code does. In particular, never rename or swap a function's parameters in its definition
  alone: the header and every caller would then pass the arguments to the wrong names (hk1, 2026-10-18: a "match"
  of CFeTexDict::Alloc made this way was reverted). A parameter-order change means the declaration, the definition
  and every call site together, keeping each call's values.

## Workflow

1. `python tools/tryfn.py <va>`: the current score and the aligned diff (`!r` register, `!s` stack slot, `!i`
   operand, `!x` different, `!<`/`!>` missing/extra, `!o` moved). Read the function's NONMATCHING note: it lists the
   forms already tried. Do not repeat them.
2. Triage before editing: missing/extra instructions and real operand differences first; register-only and
   jump-offset rows last (they often follow from the first kind).
3. Write 3-6 alternative versions of the function in one file (each after a line `=== name`) and score them all in
   one build: `python tools/tryfn.py <va> --variants FILE`. Add `--apply-best` once a variant beats the current score.
4. Keep the change only if the score drops. Try close variants of an idea before dropping it.
5. Update the annotation: `// FUNCTION: 0x...` alone for a match, else `// FUNCTION: 0x... (NONMATCHING <what is
   left>; tried: <forms>; best score N)`. The note must be in parentheses.
6. Finish with the RESULT line the task asks for.

## Levers that worked in this project (try the ones that fit the diff)

- **Re-read, don't cache:** a pointer local for a member or global table the game re-reads at every use changes
  registers; write the full expression each time (`m_track->m_points[i]`).
- **Statement order:** read first what the game loads first; split one expression into two statements when the
  game's operand order or constant folding differs (`y = a; y *= b;`, `(r+1)*0.5f` as its own statement).
- **Stores in each branch:** a value the game stores in both arms is assigned in each arm (`if (c) y = a; else y = b;`),
  not once after the if.
- **Loops:** walking pointers vs indexes (match the game's addressing); `unsigned` counters; a loop the game unrolls
  fully is written out; an unrotated loop (test at the top, `jmp` back) is a done-flag loop
  (`bool done = false; while (!done) { if (x == END) done = true; else {...} }`) or a do-while whose condition an in-body
  exit settled.
- **Early return:** a `return false` block the game places mid-function is an early return, not a flag.
- **Return values:** a CVec4/CMatrix returned by value is read through EAX by the game when written `x.v = f().v;` or
  used inside an expression; `T x = f()` reads the slot.
- **Types:** signedness and width (byte vs int, `unsigned short`), a bool return, a byte array that the game clears
  with two dword stores, exact float constants (`0.416666657f`, folded `1.0f - 1.3f`).
- **Locals in blocks:** two locals that share one stack slot in the game live in disjoint `{ }` blocks; struct locals
  whose dead stores the game keeps are members of one struct whose address escapes.
- **Callee stand-ins** (harness files): a stand-in must take its arguments in the game's registers
  (`python tools/standinaudit.py --conv --tu <tu>`); a leaf stand-in clobbers registers with `LEAF_CLOBBER()` and makes
  no calls; when the real callee body is in src, using it in the harness is often best.
- **Parameter order** (only when the function has two or more scratch register parameters): declare the stack
  parameters first and the register parameters after them, the EAX one last; change every call site and stand-in
  together. If every order scores the same, the cause is in the body.

## When to stop

- After about 10 builds without a lower score, or when only register choices differ and none of the levers above
  moves them: record what you tried in the NONMATCHING note and stop.
- x87 operand reorderings (`fld/fmul/faddp` in a different order) are usually not fixable: fix the rest, then stop.
