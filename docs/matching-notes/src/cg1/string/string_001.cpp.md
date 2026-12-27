# Matching notes: src/cg1/string/string_001.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x001B2EF0 IntToWStr

FUNCTION: 0x001b2ef0 ?IntToWStr@@YAPAGPAGIHG@Z
p592: MATCH. The game passes dst in EAX (copied to EBX at entry), value in ECX, minDigits/separator on the stack. The
register choice follows the pad code: `for (i < pad) out[i] = '0'; out += pad` (and every pointer-compare form) left dst on
the stack, while the zero pad written as a count-up `while (minDigits > count) { *dst++ = '0'; count++; }` on the parameter
itself (no `out` local) gives dst=EAX and the game's rep stosd pad. (`count < minDigits` flips the compare operands.)
Decimal, at most 12 digits, a separator every three digits if one is given, zero-padded to
minDigits. Returns the terminator.
esc514: `extern inline`, defined here only (cg1/wstring.h declares it). The game's callers keep no XMM or
scratch value across the call (0 of 29 sites, esc512) although the body uses no XMM register: a COMDAT
(inline) callee is clobber-all for its callers (R6b). `extern` makes this module emit the copy although
nothing here calls it, so it stays at its place in the module (a header inline's copy would go to the
first module that calls it). build/agent_esc514/lab9a.cpp.

## 0x001B2F90 CopyToNextArg

m8v (16 unchanged, 18 forms): equal arms on the locals 16, on the `*dst` / `*fmt` loads 36, on `*s` 70-76.
FUNCTION: 0x001b2f90  (m40x 16 -> MATCH in 13 builds: equal arms on d++; before: m9v unchanged, 42 forms, 16-46: equal arms with ordered conditions do not move ECX / EDX here. k4s, was 36: the character written is a variable of its own, set in both arms of the '%' test, the second character read straight into it. Left: only ECX / EDX exchanged between d and the character. d declared first, the write in both arms (62), as a helper, stores swapped (20), `*s` tests (29), int types (27-64): 16 or worse. Older: one variable c in every loop shape 36-82; `return *s - '0'` after the increment is WRONG code)
Copies format text up to the next "%1".."%9" and returns the digit, or 0 at the end of the
format. "%%" is a literal '%'; a '%' before anything else is dropped.

m40x: d++ with equal arms, for the match only (16 -> 0): the compares leave no code but give d enough uses to be
given a register before the character (tools/regorder.py: d 26, character 68; two levels are not enough).

## 0x001B3150 WStrCmp

FUNCTION: 0x001b3150
esc164: the game's loop is not rotated (test at the top, `jmp` back) because it is a do-while whose
condition `c <= d` is already known true at the bottom (the `c > d` return precedes it): c2 folds the
bottom test into an unconditional jmp. A `for (;;)`/`while` loop is always rotated (score 22).
*b is read after the c test (and again in the `!c` arm, as two returns): with `d = *b` loaded
before the test LTCG swaps the two pointers' registers (a=EDX, b=EAX->ESI; score 4). The inlined
copy in 0xBBB90 (cmp word [esi+eax],0 in the `!c` arm) shows the same order.
Code-unit comparison: -1, 0 or 1 (a=EAX, b=EDX).
