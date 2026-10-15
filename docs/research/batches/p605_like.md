p605_like report

Result: 2 MATCH (0x68980, 0xE9900) of 18 assigned (19 VAs); 12 attempted. Whole-tree progress after: 2628 matched (no TU dropped; progress.py --force run on all 7 touched TUs).
tools/tryfn.py prints each function's "diff:" block BEFORE its "0x... name: differs" header line (note for the pack/tool docs: easy to misread as after).

va | size | status | attempts | note
0x68980 | 0x246 | MATCH | 4 | inner prompt switch (byte table over states 1..8): 1/4/5/8 `return`, 3/6/7 dead store `a = 0; break;` keeps three distinct arms (all-break collapsed the table to 2..7: 11 operand/3 regalloc/2 different/1 missing -> 1 different); remaining row was the D0890 stand-in taking flag on the stack: reading `flag` first in the stand-in puts it in CL (ret 0x10) -> instructions agree. Look-alike 0x68D00 only hinted switch form.
0xE9900 | 0x6A | MATCH | 1 | tail of Slot0: `if (phase > 4) { if (phase == 5) ...; } else SetCameraTarget();` puts the SetCameraTarget block last as the game does (12 moved/1 different -> 0). Layout trick: write the out-of-line arm as the else of the > test.
0xE99A0 | - | not-attempted | 0 | (Release; old note: (layer+1)<<4 then +4)
0x6E410 | 0x66 | NONMATCHING | 1 read | game pushes EDI at entry before `dec eax; jne` (EDI = SetState arg 1, no shrink-wrap), ours pushes only on the SetState path; 3 rows unchanged
0xCB040 | 0x1B0 | NONMATCHING | 1 | xmm numbering only (game 1.0=xmm2 0.5=xmm3 X=xmm1 Y=xmm4); hoisting s_arrowX/Y into locals changed nothing (reverted)
0x7EC80 | 0x2F0 | NONMATCHING | 3 | block layout of shared cue (game: right after CE080, CE140 arm jumps back); tried else-if + shared cue + goto rest, labelled cue inside the left arm + goto from right arm: LTCG normalises all to the same layout (reverted to the original source)
0x7AD30 | 0xB7 | NONMATCHING | 2 | 13 -> 11 operand rows: game stores g_options.autosave = 0 before g_fe_557A6C in case 0 (kept, via a local cursor). Left: constant 1 in EBX (push ebx / mov [..],ebx), `int one = 1` in the push/store did not move it
0xBFBE0 | 0x58 | NONMATCHING | 1 read | hidden CMatrix return slot in EBX (LookBasis 0xBFB50 pushes it): the known esc "return slot in EBX" class (also 0x121C00, 0x126520 callers); not retried
0xC7F10 | 0xD3 | NONMATCHING | 1 read | SetupFull now compiles with this on the stack and ret 4 (the harness/ TU caller FeTitleSetStyle in the same TU decides it) so rows are mostly convention; left
0xCD560 | 0x6A | NONMATCHING | 1 read | Release: LTCG hoists layer*16+4, game hoists only layer*16 and adds +4 per iteration (lea edx,[edi+ecx+4]); same class as 0xEEFD0; not retried
0xCFDE0 | 0x103 insns | NONMATCHING | 1 read | 1 regalloc/1 extra/1 missing: loop head `lea edx,[eax+2]` vs game `mov edx,[30CC]; add edx,2` (old note lists tried forms)
0xBA990 | 0x129 insns | NONMATCHING | 1 | Close: only `xor ebx,ebx` position (before the m_67/m_66 stores in the game); moving m_65 = false first made it worse (reverted)
0xC4620 | 0x68 | NONMATCHING | 1 | Init: Register(3) in place of the open-coded layer/list stores compiles identically (kept, cleaner); the game's item loop walks from item+0x10 with eax and zeroes via EDX/EDI; not matched
0x97E30 | 0xA1 | NONMATCHING | 1 read | PollDone: game loads this from the stack into ECX and compares mode against a register 1 with the `mode != 1` arm first; homes EAX/EDX vs ECX/EAX; earlier notes list the tried forms
0x85AC0 | 0x1ED | NONMATCHING | 1 read | blocked by the NONMATCHING callee 0x85880 (this arrives on the stack in ours, EAX in the game): call site push edi vs mov eax,edi
0xD0860 | 0x29 | not-attempted | 0 | known convention problem (text id in EDX, four stack args; many forms tried by an earlier agent)
0xDD250 | 0x3D9 | not-attempted | 0 | large (second loop); not started
0x81800 | - | not-attempted | 0 | not started
0x92E70 | - | not-attempted | 0 | not started
0xBA100 | - | not-attempted | 0 | Update (old note: load/store scheduling of g_feTextureId); not started

Before/after TU counts (tryfn status lines): C_vt_003AC200 0/1 -> 1/1; C_vt_003AB500 26/61 -> 27/61; the others unchanged (screens_014 3/5, screens_019 14/19, C_vt_003AB4F0 2/8, C_vt_003AB568 3/5, C_vt_003AB480 3/7). progress.py whole-tree after: 2628 matched.

New matching rules / lessons:
- Byte-indexed switch tables need >= 3 DISTINCT arm bodies at lowering time: if two empty-looking arms are both `break`, the compiler builds a direct table over the narrower range. Give one set of states `return` and the other a dead store + `break` (0x68980).
- Out-of-line arm placement: write the arm the game puts last as the `else` of a `>` test (`if (x > 4) {...} else Arm();`) (0xE9900).
- Harness stand-in whose flag/bool param went to the stack: read the bool as the first thing in the stand-in body to put it in CL (0x68980's D0890 stand-in, harness/frontend/flow/C_vt_003AC200.drv.cpp).
- Shared tail "cue" blocks (0x7EC80): if/else-if, goto into the arm, goto out of it all give the same LTCG layout; not source-controllable that way.

Split corrections: none.

Merge items: none (no shared header edited).

Proposed symbols.csv rows: none.

Context pack gaps:
- tryfn output order (diff block precedes its function header) is not documented; the pack could tell which block belongs to the target.
- Pack for 0x68980 listed the D0890 stand-in as DIFF only via standinaudit (flag on stack); the pack could print the stand-in's own convention next to the original.
- No per-function size for functions in TUs listed with the whole-TU diff; pack "run:" runs the whole TU (30-60 functions) each time (3-6 s, fine).

Files changed:
src/frontend/flow/C_vt_003AC200.cpp
harness/frontend/flow/C_vt_003AC200.drv.cpp
src/frontend/widgets/C_vt_003AB500.cpp
src/frontend/widgets/C_vt_003AB480.cpp
src/frontend/screens/screens_014.cpp
