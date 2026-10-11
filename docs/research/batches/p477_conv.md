p477_conv report (3 matched, 1 improved, 8 not reached/unchanged of 12; ~46 tool calls)

va | size | status | attempts | note
0x000C3260 | 63 | MATCH | 1 | C_vt_003AB4B8 FreeEntry(unsigned char slot). Cause: the game hoists `m_layer + 1` once (EDI) and the byte slot then stays in EBX; we recomputed it per call and the byte param was put on the stack. Fix: `int layer = m_layer + 1;` before the if. progress C_vt_003AB4B8: 1/6 -> 2/6.
0x0019D360 | 79 | MATCH | 3 | worldstream QueryB. Two fixes: (1) harness stand-in CCollMesh::Query (harness/world/worldstream.drv.cpp) had this in ESI (the local x took EDI); an extra use of x (`g_sink2 = x * 3 + x;`) moves `this` to EDI like the game, then slot arrives in ESI unsaved. (2) `bool hit = Query(a,b) == 1; return hit;` gives `sbb al,al; inc al` where `return Query(a,b) == 1;` gave `sbb eax,eax; inc eax`. progress worldstream: 19/24 -> 20/24.
0x0015B100 | 88 | NONMATCHING (improved, convention itself already equal: this=EAX, out on stack, ret 4) | 3 | CCamRig::Export. Named locals `CMatrix *m = &m_mat; CVec4 *q = &out->quat;` and `float b8 = m_b8` stored after them give the game's three callee-saved regs (game out=EBX, m=ESI, quat ptr=EDI; ours out=ESI, m=EBX, quat ptr re-derived from out). Using q[1] for the pos store makes `out` reload from [ebp+8] (CONV_STACK). Left in the better-shaped form.
0x000D0860 | 41 | NONMATCHING unchanged | 0 new | game: textId=EDX, this=EBX (only forwarded to 0xD0890), 4 stack args, ret 0x10. Ours: textId=ECX, this=EAX. Not retried (prior notes list 5 forms).
0x00097AF0 | 65 | not attempted | 0 | esc36 dispatcher; PollPrompt's this EBX vs ESI.
0x000FBE80 | 66 | NONMATCHING unchanged | 0 | this must be EDX (stack ip, ret 4) AND the byte-extraction body issue shared with IpToString 0xFBE20: two causes.
0x00011030 | 73 | NONMATCHING unchanged | 0 | CLoadQueue ctor this=EDX (zero in ECX, pointer in EAX); ours EAX/EDX/ECX. Not retried.
0x0014E780 | 75 | blocked | 0 | flag must be ECX (full register pushed on to 0x150040/0x150260), type=EDX. Needs `flag` widened from char (R2 keeps byte params on the stack) but the signature is shared with src/physics/corona.cpp and harness/physics/corona.p407.cpp (p476's files) so I did not touch it. Suggest: after p476, change flag to int in include/audio/trackaudio.h:79, corona.p407.cpp:50, audio_015.cpp:669.
0x000FC3D0 | 77 | not attempted | 0 | vector-ctor (??_H) loop plus this on stack: see the existing note.
0x000340E0 | 78 | not attempted | 0 | out-of-line Lerp is the HEADER_INLINE in include/core/vec4.h; fix is a header-owner reconciliation (named-pointer form), see the note in render_007.cpp.
0x00134F80 | 81 | NONMATCHING unchanged | 0 | this ESI (game) vs EDX; known container-constructor gap.
0x001B3CD0 | 98 | NONMATCHING unchanged | 0 | this in ESI+EBX (game ECX, locals ESI/EDI/EAX); previous forms listed in the note.

New rules
- A byte param (`unsigned char`) that the game keeps in EBX (movzx ebx,bl) but we leave on the stack: look for a repeated expression the game CSEs into one callee-saved register (here m_layer+1 -> EDI); hoist it into a named local before the first branch (R3b-style).
- Harness stand-in `this` in ESI instead of the game's EDI: give the other long-lived local more uses after the opaque call (3 stores instead of 2); the local that is used more takes ESI, so `this` gets EDI.
- `return f(...) == 1;` gives `sbb eax,eax; inc eax`; `bool r = f(...) == 1; return r;` gives the game's `sbb al,al; inc al` (bool-typed result).
- A struct-pointer local named before the stores (b8/m/q) makes the allocator keep three callee-saved values across a call, as in the game, but which one gets EBX still follows use counts.

Files edited: src/frontend/widgets/C_vt_003AB4B8.cpp, src/world/worldstream.cpp, harness/world/worldstream.drv.cpp, src/camera/C_vt_003A93D0.cpp. No header changes.
Context pack remarks: none (no pack used; tools/tryfn.py prints the whole TU, which makes finding one function's diff slow; a --only filter would help).
