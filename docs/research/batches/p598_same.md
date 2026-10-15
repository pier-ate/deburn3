p598_same report (second attempt). 0 of 12 matched. TU counts before/after: render2d_006 15/35 -> 15/35, render2d_005 22/51 -> 22/51 (re-run with --force).

Files changed (only):
src/cg1/render2d/render2d_005.cpp   (FeDrawAnchoredRect: running cell index `base++` in the for-increment, no cell local; annotation extended; still NONMATCHING)

va | size | status | attempts | note
0x1C6850 | 102 | NONMATCHING | 0 | 2 regalloc rows (SIB order [edx+eax+4] vs [eax+edx+4]); esc33/68/69 already tried 30+ variants; not retried
0x1C67D0 | 127 | NONMATCHING | 0 | 2 regalloc rows; cause is the callee Step2DPool 0x1C63A0 (NONMATCHING, takes acc in ECX not EAX), so Render cannot match until that does
0x1C57C0 | 216 | NONMATCHING | 1 | 12 rows; `CVec2 v(w,h); v/v` plus pivot*size gave the identical diff (compiler normalises the commutative mulss order; divss xmm2,xmm0 vs xmm0,xmm2 unchanged); reverted
0x1C58A0 | 253 | NONMATCHING | 0 | 12 rows, same cause as 0x1C57C0
0x1C81C0 | 288 | NONMATCHING | 0 | 21 rows: ESI/EDX/EBX rotation of batch count/loop end/temp; earlier agents tried 8 variants
0x1C6500 | 340 | not attempted | 0 |
0x1C4750 | 233 | NONMATCHING | 0 | 2 regalloc rows (case-3 first lea via ECX instead of EAX; previous tries kept)
0x1C4850 | 233 | NONMATCHING | 0 | same 2 rows
0x1C35B0 | 405 | NONMATCHING | 3 | 122-insn original; ours 123 insns, 42 regalloc + 9 operand rows. Variants: running index at use (123), idx++ at loop end, for-increment (current), no `cell` local (original re-evaluates layout->cells each use). The compiler still hoists a row-end base+cols*12 (extra `mov eax,ebx; add eax,edx; mov [ebp+0xc],eax`), and puts g in ESI (original EDI) and the callee pointer in ECX (original adds cells+off into ECX then calls [ecx]).
0x1C4320 | 495 | NONMATCHING | 1 | 11 operand rows: size*pivot vs pivot*size in source gives identical output, so the mulss operand order is not source-controllable here; reverted
0x1C4FA0 | 509 | not attempted | 0 | diff shows 353 vs 338 insns (not a same-count function)
0x1C4510 | 566 | not attempted | 0 | previous annotation lists 8 tried variants

New rules: none (commutative float multiply operand order is not changed by swapping source operands of CVec2 operator*, observed on 0x1C4320 and 0x1C57C0).
Split corrections: none. Merge items: none. symbols.csv rows: none.
Pack problems: tryfn.py prints each function's "diff:" line BEFORE its name line, and prints all functions of the TU; harness left column is the original, right is ours (0x1000xxxx addresses). The pack's 0x1C4950/0x1C4FA0 sizes did not match counts printed (assigned 0x1C4FA0 shows 353 insns, not same-count).
