p582_culprits report

va | size | status | attempts | note
0x1B2C60 Utf8ToUnicode | - | still differs; entry convention already right (dst=EAX, src=EDX, size on stack) | 3 | FUNCTION line had no mangled name, so the harness reported "symbol not found"; added ?Utf8ToUnicode@@YAXPBDPAGH@Z. Remaining diff: orig keeps `first` in ESI and the table index in ECX (ours: index in ESI, first in CL) and has one exit tail (ours duplicates it for the pre-loop exit). Tried: for(;;) with combined test (no change), if(first){for} with trailing break (worse: duplicates cmp size), ch = first; src++ rewrite of the switch (worse: src moves to ECX). Reverted to the while form.
0xC9240 SetText (C_vt_003AB490) | - | still differs; entry convention right (ret 4, bool) | 1 | only the store order inside the two rect-reset groups; reordering the source fields (size/colour before parent/pos) gives byte-identical output, i.e. the scheduler ignores source order here. Reverted.
0xCCC90 Func_CCC90 | - | still differs; entry convention right | 1 | the zero lives in EBX (ours) vs EDI (orig) because our m_active byte store wants a byte register; moving the store after the first Free call does not change it (compiler puts the store right before the first call). Reverted.
0x1C1B20 SetupFontText | - | still differs; entry convention right (EAX this, EDX text, ret 0x14) | 2 | tried sw/off before the stores (worse), stores then inv then sw (stores+divss order now matches the game, but xmm allocation/frame worse: height gets reloaded from [ebp+0x1c]). Reverted to original form.
0x1C6850 CFeTexDict::Alloc | - | still differs; entry convention right | 0 new | not retried (32 variants already in the NONMATCHING note); orig null path is `mov eax,8 ; mov [eax+0x38],ecx ; ret 4` placed first.
0xD4700 Func_D4700 | - | still differs; entry convention right-ish (this on stack, c in EDX) | 1 | tried {a,b} by shifts: worse and made Func_D5DA0 (previously MATCH) differ; reverted. KEY FINDING: the game has no `sub esp,8` frame and tests 64-bit masks straight from the stack pair [esp+8],[esp+0xc] with `and ecx,mask ; xor edx,edx ; or ecx,edx`: the real signature is almost certainly (unsigned __int64 flags, int c), with this on the stack and c in EDX (ret 0xC = this + 8). Our 3-int form with a 64-bit view of &a forces a spill. Changing the signature touches include/frontend/widgetmgr.h:455 plus ~190 callers (many pass lo, hi) and ~20 harness stand-ins; not done. Merge item below.
0xB9620 Open | - | not worked | 0 | draft: the harness diff is ~380 lines (whole body differs), entry already this+mode on the stack, ret 8; too large for this batch.
0xCBE40 SetPromptTexts, 0x15F10 LoadStep | - | not attempted | 0 | budget (about 45 tool calls used; prior notes list register-swap / unresolved-callee blockers)

Final-link effect: none measured (no function reached MATCH; no final link run).
TU counts: `python tools/progress.py unicode` before 2611 matched whole-tree, after 2611; widget TUs (C_vt_003AB490/5A0/5D0) and render2d_005 were edited and restored to their original text (git diff shows none), so no count changed.

New matching rules / findings
- tryfn prints a function's diff BEFORE its header line; with several TARGETs in one TU the blocks are easy to attribute wrongly.
- A FUNCTION line without a mangled name ("// FUNCTION: 0x... NONMATCHING") shows as "symbol not found"; add the mangled name so the harness diffs it.
- Field/statement reordering in an inline reset group (FeAddChildInline/FeResetRect) does not change MSVC's store order (scheduler decides); don't spend attempts on it.

Merge items (header owners)
- include/frontend/widgetmgr.h:455: C_vt_003AB5D0::Func_D4700(int a, int b, int c) is probably (unsigned __int64 flags, int c) in the original; needs a coordinated change of ~190 callers and harness stand-ins. Worth one dedicated batch (D4700 is blamed for 18 neighbours).

Split corrections: none.
Proposed symbols.csv rows: none.
Pack gaps: none (no pack used); tryfn output of an N-TARGET TU is hard to attribute to a function, a "--only 0xVA" option would help.

Files changed:
src/cg1/string/unicode.cpp
