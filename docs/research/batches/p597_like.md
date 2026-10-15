p597_like report (frontend look-alike batch). Stopped early at ~65 tool calls: every function in the list was already a stalled NONMATCHING with documented attempts; one improved, none matched.

va | size | status | attempts | note
0xBFB50 | 0x8b | NONMATCHING | 1 (diff review) | LookBasis: hidden return slot arrives in EBX in the game; look-alike 0x11A720 takes it on the stack (same body shape), so the look-alike cannot help; the body matches, only the convention differs (unchanged)
0xD4080 | 0xf8 | NONMATCHING | 1 (diff review) | xmm assignment only (esc11 already tried 8 variants); not touched
0xAC760 | 0x1bc | NONMATCHING | 1 (diff review) | 840-insn diff, whole-function scheduling/stores order; not tractable
0x68620 | 0x2a3 | not attempted | 0 | out of budget/stopped
0xB8A10 | 0x1a6 | not attempted | 0 |
0xB03B0 | 0xab | NONMATCHING | 2 | ours pads `push ecx` and keeps EDI until the end; game pops EDI right after Poll and has no pad. Dropping the CVec2 from the CCC90 stand-in (online_standins.h ONL_ALIGNED_CALLEE) fixes State3 (diff 3 operand/2 moved: global store order only) but TU C_vt_003ABE14 falls 9/12 -> 3/12 (OnlineSetLeavePrompt etc. need the pad). Reverted (both files byte-restored, TU back to 9/12)
0xAFF30, 0x938C0 | NONMATCHING | 0 | not attempted
0x97AF0 | 0x41 | NONMATCHING | 1 (diff review) | Slot0: the leftover is PollPrompt's this arriving in EBX instead of ESI (callee body, not Slot0); not touched
0xD1440 | | not attempted
0x95F10, 0x79590 | | not attempted
0xC3620 | 0xcc | NONMATCHING | 1 (diff review) | Release: 4 regalloc rows in the tail FeListFree unlink (orig ecx/ecx, ours edx/ecx); look-alike 0xB8360 has no such tail; not changed
0xE4270 | 0xcb | NONMATCHING | 1 | order of xorps xmm1 vs movss xmm2,0.5: look-alike 0xE41A0 has a run-time pivot.x so it gives no hint; not changed
0xB6ED0 | 0xbe | NONMATCHING | 1 | this in EAX (ret 8) vs stack (ret 0xc): convention; unchanged
0xE32F0 | 0xbc | NONMATCHING | 1 | scheduling of SetupBar arguments; unchanged
0xCCC90 | | not attempted
0xB2350 | 0x9f | NONMATCHING | 3 | annotation fixed (missing space before "(NONMATCHING" made the harness say "symbol not found"). Rewrote the body: g_textBank->strings assigned in each arm and first-button index read before the branch, SetPromptTexts called directly -> removed the strings reload and the esi hoist diff. Left: regalloc (game keeps strings in EAX over the join, ours EDX) and `push 2` after `mov ecx,0x550DA0 / xor al,al` (ours before). Row count about 20 -> 14
0x7F9D0, 0xB5AE0 | | not attempted
0x98370 | 0x55 | NONMATCHING | 1 | Slot0: frame/EBX this convention as already annotated; unchanged

Counts: attempted 11 (reviewed diffs), matched 0, improved 1 (0xB2350), assigned 21.
TU counts (harness): C_vt_003ABE14 9/12 before and after; C_vt_003ABF9C 5 matching after (my edit touched only the non-matching ShowResultPrompt). Others untouched.

New rules / findings:
- tools/tryfn.py / harness --show print each function's diff block BEFORE its "differs/MATCH" heading line (the heading comes after the block). Easy to misattribute; the lookalike diff of the target is the block just above its own heading.
- harness status "symbol not found" can be caused by a missing space between the mangled name and "(NONMATCHING" in the FUNCTION annotation.
- The CVec2 in the CCC90 stand-in (harness/frontend/online/online_standins.h) forces the `push ecx` pad in every caller; State3 0xB03B0 has none in the game, the others do.

Merge items: none. Split corrections: none. Proposed symbols.csv rows: none.
ctxpack gaps: the pack shows the diff for no function (had to run tryfn on each); the look-alike for convention-bound functions (0xBFB50, 0xB6ED0) shares the body but not the convention, so lookalike.py should flag convention differences.

Files changed:
src/frontend/online/C_vt_003ABF9C.cpp
