p533_near report

va | function | result | note
0x000AF7B0 | COnlineScreen3ABE14::Activate | MATCH | permuter best body applied to src, then stand-in fix (below). NONMATCHING removed.
0x001653A0 | FlowScanEntries (race_001) | NONMATCHING | 3 runs: timer = ft; timer += m_1040 (compiler flips to m_1040 first, worse); count/best declared before timer (no change); local n = m_numEntries after the store (worse). Still: orig loads frame time then count; ours count then frame time. Note unchanged.
0x0010E610 | SetPartTarget (crashprops) | NONMATCHING | 6 runs: pointer copy for the target stores, pointer copy for the flag rmw, time store before flags, flag via local, flag via (unsigned char*)s [0x1015]; none moves the flag load below the three target stores. Note extended.
0x0001EFE0 | ResetEventRecords (profile_002) | NONMATCHING | 1 run (operand order of ev); no change. records goes to EDI in ours vs EDX in the game, plus ebx/ebp swap. Not pursued further.
0x0009FE30 | COnlineScreen3ABF34::Func_9FE30 | NONMATCHING | 3 runs: const float& popupW, list.pos store moved into the Setup argument via comma expression (worse: pos store after the width load but width still loaded after lea/count store). Game loads g_fe_56EB58 right after the final m_count++ and before `lea eax,[edi+0x1284]`; the existing float-local attempt gives frame 0x44. Source reverted.
0x00168D60 | C_vt_003A964C::PickNext | NONMATCHING | 3 runs: swap b80/b70 store order (worse), racer=0 (dead store removed, no change). m_racer reload goes to EDX, game EAX.
0x00061370 | Func_61370 (loadscreen) | NONMATCHING | 1 run: `int t1 = mode - 1; if (t1 != 0)` (no change). Mode word in EDX, game ECX.
0x0017DBE0, 0x0002AEA0, 0x0008B180, 0x0013FA60, 0x001C4750, 0x001C4850 | | not-attempted | their existing notes already list 5+ failed variants each; budget spent on the cheaper ones.

Matched: 1 of 8 attempted (of 13 assigned).

TU counts before -> after (progress.py):
frontend/online/C_vt_003ABE14  8/12 -> 9/12
race/race_001                  19/41 -> 19/41
vehicle/crashprops             13/21 -> 13/21
profile/profile_002            11/19 -> 11/19
frontend/online/C_vt_003ABF34  24/47 -> 24/47
ai/C_vt_003A964C               1/2 -> 1/2
frontend/loadscreen            35/44 -> 35/44

New matching rule:
- A stand-in whose real `this` arrives in EDI (here 0xBC4F0 Func_BC4F0, this=EDI) is compiled by us with this=ESI unless it has competing callee-saved values. Give the stand-in a second local that lives across the g_s1Clob() calls and is used >= 3 times (`int keep = g_s1Sink[41]; ... + keep` in three places); one use is not enough. Then `this` takes EDI and the caller's `mov edi, <obj>` before the call matches. (RULES.md rule 5 "this in EDI: give a later param or a local more uses" confirmed.) A NONMATCHING note blaming "ESI instead of EDI at the last call" is a stand-in problem; check the stand-in's register use first.
- Permuter best.cpp bodies can be applied by pasting the function; the last diff line was a stand-in issue, not source.

Files changed:
- src/frontend/online/C_vt_003ABE14.cpp (Activate: permuter body, NONMATCHING dropped)
- harness/frontend/online/C_vt_003ABE14.state1.cpp (Func_BC4F0 stand-in: `keep` local)
- src/vehicle/crashprops.cpp (note only; code restored)
- src/race/race_001.cpp, src/profile/profile_002.cpp, src/frontend/online/C_vt_003ABF34.cpp, src/ai/C_vt_003A964C.cpp, src/frontend/loadscreen.cpp (experiments reverted; code unchanged)

Merge items: none. Symbols: none. Split corrections: none.
Pack/tool note: tryfn prints each function's diff block detached from its status line (diffs appear several functions later); finding the right block needed grep on distinctive operands.
