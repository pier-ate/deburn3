p599_same report: 0 matched / 12 attempted / 12 assigned. TU counts unchanged: audioengine 56/80 -> 56/80, physics_002 16/58 -> 16/58.

va | size | status | attempts | note
0x1C9DE0 | 108 | NONMATCHING | 2 | 4 regalloc rows (free-list push: game loads [this+0x30] into ECX for both loads, ours EDX then ECX). Tried a cached SBankFree* local and a post-hoc fr2->head store: score unchanged (4). Source left as before.
0x1CA270 | 214 | NONMATCHING | 2 | game loads count into ECX (cmp ecx,1) and 'other' into ESI after push esi, pos in XMM3-5; ours compares [edx+8] in memory, pos in XMM4-6. Tried count-first order and other-inside-the-if: no better (other-inside-if gives count in ECX but other in EDX). Source restored to the original order.
0x1CB5B0 | 264 | NONMATCHING | 2 | the three +0x130..0x138 -> +0x114/0x118/0x11C moves: the scheduler keeps the source store order whatever the load order (tried self-store-first, locals c138/c134/c130 with the game's store order; code identical to before). Kept the locals form (same code).
0x1C9C80 | 348 | NONMATCHING | 0 | not retried (xor ecx / xor edi order in the not-loaded block; earlier notes list many forms).
0x1CC700 | 521 | NONMATCHING | 0 | not retried (SSE scheduling at the top; earlier notes list many forms).
0x12E450 | 127 | NONMATCHING | 3 | game layout: false return (xor al,al; ret) first, true block (mov al,1) after. Ours puts the true block first. Tried: swapped first-mix operand order (no change), && chain returning true, return !(...||...) (worse: 29 vs 30 insns). Original form restored.
0x12C530 | 192 | NONMATCHING | 1 | else arm (movss xmm0,0.25; jmp back) is placed after the final ret in the game, inline in ours. Tried negated condition (if (!field) hi=0.25f else {...}): same layout. Restored.
0x12D310 | 334 | NONMATCHING | 0 | not retried (b=EBX/out=ESI homes).
0x1309F0 | 335 | NONMATCHING | 1 | MeshClosest: found the cause is the TriProject stand-in/real callee (0x130700): its first arg is passed in ECX by our LTCG choice where the game uses EAX, plus the pointer reload ECX/EDX. Moved the pointer/tri increments out of the for header: no change. Restored? (kept: increments at the end of the body, identical code).
0x1293D0 | 478 | NONMATCHING | 1 | frame 0xd4 vs 0xe4. Cause found: the harness LookBasis stand-in (0xBFB50, harness/physics/physics_002.standins.cpp:73) is compiled with the hidden return slot as a stack arg (push ecx) where the game passes it in EBX (convprobe: regs[eax ecx ebx]); this changes register pressure so pose is kept in EBX instead of a stack slot with ECX. The rep movsd copy already matches. A raw int[16] copy gave the same code. Restored.
0x129040 | 597 | NONMATCHING | 0 | not retried (stack-slot web, many prior attempts in the annotation).
0x1314D0 | 685 | NONMATCHING | 2 | game: test al,al / mov [esp+0xc],0 immediates, ours hoists xor ebx,ebx (cmp al,bl). A float zero variable for n.x/n.y/w gives identical code (score 130 both ways: the xmm3 zero is already shared).

Files changed (all are equivalent-code edits; no function changed status):
src/cg1/audio/audioengine.cpp   (CStreamVoice::Func_1CB5B0 store locals; same code; FindListener and BankNodeMove restored)
src/physics/physics_002.cpp     (MeshClosest loop increments moved to end of body; same code; others restored)

New matching rules: none confirmed.
Observation: harness.py --show/--only prints a function's diff rows displaced (rows for function N can appear under header N-1 or after unrelated headers when a header has no rows); use --dump <symbol substring> and read our disassembly against xbedis instead. tools/tryfn.py printed another function's diff for 0x12E450/0x1309F0 (whole-TU rows).
Split corrections: none.
Merge items: none (no header changes).
Proposed symbols.csv rows: none.
Context pack issues: the pack's 'differs' functions with "instructions agree" give no register detail; equiv's first-difference index (#38 eax vs ecx) is the only hint. For callees that are compiled (not stand-ins) like TriProject 0x130700 and the LookBasis stand-in, the pack should say whether their convention in the harness build matches the original (it does not here: ECX vs EAX, hidden return on stack vs EBX).
