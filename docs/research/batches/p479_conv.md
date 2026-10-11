p479_conv report (calling-convention pass, 12 assigned, 0 matched, 10 attempted)

va | size | status | attempts | note
0x00097AF0 | 65  | NONMATCHING | 0 (inspected) | Slot0 itself is fine; the diff is PollPrompt 0x97EE0's `this` arriving in EBX not ESI (the dispatcher does `mov esi,ecx` in the game). Already heavily explored by esc36; not retried.
0x0014E780 | 75  | NONMATCHING | 0 (inspected) | Game: this/pos/t on the stack, flag=CL, type=EDX, and the flag is pushed as a full ECX dword to 0x150040/0x150260. Blocked by those callees (Func_150040/150260, same TU, NONMATCHING: pos on the stack in ours). Fix 0x150040's convention first.
0x000FC3D0 | 77  | NONMATCHING | 0 (inspected) | this in EBX plus the ??_H vector-constructor call; earlier notes stand.
0x000340E0 | 78  | NONMATCHING | 0 (inspected) | Lerp(const CVec4&, const CVec4&, float): game has all three on the stack, ours moves `a` into ECX. Needs a direct-parameter asm copy (build/agent_e2/scratch/lerp.cpp matched), but the body lives in include/core/vec4.h (shared inline, pointer-local form chosen for the HUD's inlined uses). Merge item for the vec4.h owner: provide an out-of-line twin.
0x00152B50 | 139 | NONMATCHING | 0 (inspected) | Not a convention difference: SetGains = 2x inlined ToFixed; the game stores the product back to the argument's stack slot and converts from memory (cvttss2si eax,[esp+N]); ours converts from XMM0. Same cause as ToFixed 0x152B00 (include/audio/dspfilter.h comment). equiv "convention" label is a false positive here (the stack-slot reload changes the operand set).
0x001C6660 | 141 | NONMATCHING | 3 | FOUND a real source bug: InitPoolView2D's first argument is `totalSize - poolBytes + nodeBytes` (an int; ADD edi after reloading the spilled totalSize-poolBytes), not `poolEnd + nodeBytes` as the old source had. Source now corrected (totalSize is read again, so ECX is an input as in the game). Still differs in scheduling: the game computes nodeBytes early in EDI and spills rest; ours computes nodeBytes late. Tried statement order x2 (rest before/after nodeBytes).
0x000219C0 | 144 | NONMATCHING | 1 | ReleasePlayer(char): game has player in BL (callee-saved byte) and a movsx'd index in EBP, ours takes it on the stack (ret 4). Tried `signed char` in the header+cpp (reverted): no change (the player stays on the stack; the byte param is not taken into EBX). include/game/input.h unchanged in the end.
0x00164830 | 144 | NONMATCHING | 0 (inspected) | rec in ECX vs EDX plus pointer walk based at entry+0x40 (esi = e+0x320, lea eax,[esi-0x40]); prior attempts stand.
0x00180520 | 144 | NONMATCHING | 2 | After earlier fixes the only differences: [ecx+eax+0x4ac] vs [eax+ecx+0x4ac] AND the car/flip homes swapped (game car=ESI, flip=EDI loaded after the first call; ours car=EDI, flip=ESI). Tried: esc30 integer address arithmetic (no change), flip declared in the for-init (no change). Note updated.
0x001B2EF0 | 148 | NONMATCHING | 1 | IntToWStr: game dst=EAX (copied to EBX at entry), value=ECX; ours dst on the stack (EAX is reused for the 0xCCCCCCCD multiplier, dst first used late). A top-of-function copy local `out = dst` makes ours load it from the stack at entry (closer) but it still isn't EAX. Source keeps the harmless copy local.
0x00158080 | 152 | NONMATCHING | 0 (inspected) | event in EAX vs ECX; notes of earlier agents stand; no new idea.
0x0004E3B0 | 153 | NONMATCHING | 0 (inspected) | SetPopupBar: game takes 4 pointers in ECX/EDX/ESI/EDI with only `this` on the stack; earlier notes stand.

Regression check: progress.py render2d_006 -> 14/35 and string_001 -> 5/8 (unchanged vs the tryfn run before my edit to string_001; corona edit is comment-only). Only src/cg1/render2d/render2d_006.cpp (InitSpriteView body), src/cg1/string/string_001.cpp (copy local, notes), src/physics/corona.cpp (note only) were edited; include/game/input.h touched and restored.

New rules / findings
- (render2d_006) A NONMATCHING function whose original reads an input register (ECX) that our compile drops is often a source bug: an argument that the old source never used. Check that every parameter the game reads has a use in the source (InitSpriteView passed a pointer where the game passes `totalSize - poolBytes + nodeBytes`).
- equiv "different (convention)" is sometimes a codegen difference in disguise (0x152B50: the stack-slot reload of the converted float); check the instruction diff before chasing the convention.
- Passing a byte param into BL/EBX (ReleasePlayer) is not obtained by changing char to signed char; unsolved.

Split corrections: none.
Merge items: vec4.h owner: an out-of-line Lerp (direct-asm form) is needed to match 0x340E0; Func_150040/150260 (audio_015) must be fixed before Func_14E780 can match.
Proposed symbols.csv rows: none.
Pack gaps: none (no ctxpack for this batch; used convprobe/tryfn/equiv directly). tryfn prints the whole TU's diffs; per-function filtering (--only) would save reading.
