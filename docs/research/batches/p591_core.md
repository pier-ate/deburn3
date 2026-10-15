p591_core report (0 matched of 9 assigned; 2 functions retried, 7 triaged only)

va | size | status | attempts | note
0x1AE340 | 0x3AE | NONMATCHING | 0 | no harness case (MVP/final-draft only; entry convention mgr stack, ret 4, flag=EBX already declared and matches convprobe). Needs ~40 callee stand-ins; out of budget.
0x1AE6F0 | 0x3B0 | NONMATCHING | 0 (triage) | harness-visible but callees linked /FORCE:UNRESOLVED (right column shows call ext 0x10000000): ~308 differing lines, all from missing stand-ins. Interface (stdcall, ret 8, stack cursor/mgr) already equals convprobe. Not fixable without the callee stand-in set.
0x125100 | - | NONMATCHING | 8 | 12 lines, tail only: game does `cmp byte [esi+0x215],1` BEFORE `mov eax,[ebp+0xc]`/push scale and after the worldtime store; ours loads byte into CL first. New tried: bool field, bool only, !(!=1), int cast, volatile byte ptr, scale copy, byte ptr local, 0x20E store order, duplicated time store. All 12-13 (20 worst). Annotation updated.
0x9EE60 | - | NONMATCHING | 0 (triage) | ~640 differing lines, structure differs from the start (game saves ebp and loads this into ebp after pushes; ours takes this into EBX), not a scheduling gap.
0x57040 | - | NONMATCHING | 0 (triage) | first-draft, 957 differing lines per its note; not attempted.
0x165F0 | - | NONMATCHING | 0 (triage) | first draft in a /FORCE:UNRESOLVED harness (no callee stand-ins); not attempted.
0x1CC3E0 | - | NONMATCHING | 3 variants | XMM numbering only. Loaded-order: original spills volume to [esp+8] BEFORE loading master (so master lands in XMM0, m_20*master as `movss xmm1,[esi+20]; mulss xmm1,xmm0`); ours loads master into XMM1 before the spill. Variants: level inlined (160), level declared inside if (212), operand order swapped (184), all worse than the current. Annotation updated.
0xADFE0 | - | NONMATCHING | 0 | not attempted (heavily tried previously; permuter 42).
0x977D0 | - | NONMATCHING | 0 | not attempted (zero-constant hoisting; permuter 84).

TU counts (python tools/progress.py): traffic/C_vt_003B1188 15/28 before and after; cg1/audio/audioengine 56/80 before and after; debug/entitymgr 24/39 (unchanged, not edited). Only comments changed.

Files changed:
src/traffic/C_vt_003B1188.cpp
src/cg1/audio/audioengine.cpp

New matching rules: none.
Split corrections: none. Merge items: none. symbols.csv rows: none.
Pack gaps: no build/ctxpack_p591_core.md existed (task file had no pack); harness commands had to be derived (non-drv, non-nogl stand-ins listed explicitly; .nogl files must be passed too or LNK1169 duplicates occur when globbing everything but the drv). harness --only did not narrow the output of the traffic TU (all functions printed); the diff body is printed BEFORE its function header line.
Scratch: build/agent_p591/ (variants scripts and diffs).
