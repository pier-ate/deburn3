Report p3_cg1 (9/12 MATCH harness evidence; 12 attempted)

va | size | status | attempts | note
0x001B7E40 | 0x21 | MATCH | 1 | CNetSession::FindFreeSlot (body from the existing stand-in)
0x001B6BC0 | 0x26 | MATCH | 2 | SPeerTable::ResetAll; needed a real-body stand-in for 0x1B6840 (clobbers ECX/EDX/XMM0, keeps EAX)
0x001B7420 | 0x27 | MATCH | 1 | SetPeerValue(table=EDX, id=EDI, value=ESI): inlined SPeerTable::Find, null result dereferenced at +0x18
0x001B73F0 | 0x2d | MATCH | 1 | CNetPlayer::Func_1B73F0(state, value): sets m_inSlots[i].m_04
0x001B7E70 | 0x32 | MATCH | 1 | CNetSession::FindPlayer
0x001C6AF0 | 0x32 | MATCH | 2 | Set2DTextureOutOfLine (wraps header inline Set2DTexture); SetPalette stand-in must be PIN_FUNC + clobber
0x001C8650 | 0x32 | MATCH | 3 | Set2DTexelBias(float,float): needs a dead CVec4 local (and esp,-16) and direct float stores, not CVec2(x,y) temp
0x001B6B00 | 0x37 | MATCH | 2 | OnPeerMsg(msg, unused, table) cdecl, pinned; `int id = msg->id;` first keeps msg in EAX
0x001B7EB0 | 0x3d | MATCH | 1 | CNetSession::Func_1B7EB0 (CONV_STACK_THIS)
0x001B8650 | 0x48 | MATCH | 1 | CNetSession::FindPlayerSlot
0x001C68C0 | 0x56 | NONMATCHING | 8 | CFeTexDict::Free: only lea operand order [edx+ecx+4] vs [ecx+edx+4]
0x001B6DB0 | 0x5a | NONMATCHING | 8+ (36-permutation brute force) | CNetPlayer::Reset(owner): strength-reduced pointer based at +0x30 instead of +0x34

New matching rules
- Inlined "find slot by id, return null if missing" followed by an unchecked store compiles to `xor eax,eax; mov [eax+K],v` on the not-found path (null deref kept): write `table->Find(id)->field = v`.
- A stand-in for a function that clobbers ECX/EDX (real body) must clobber them too: a stand-in that preserved ECX made the caller loop use `add eax,0x90` instead of mov esi/edi (0x1B6BC0).
- A non-LTCG CRT stub (strncpy) must be PIN_FUNC'd, otherwise LTCG gives it a register convention and the caller keeps args in ESI/EDI/EBP.
- Float setter with `and esp,-16` and no sub: a dead `CVec4 aligned;` local in the function itself (not just aligned locals in callees; the Flush2D stand-in with an aligned local did not produce it). A CVec2 temp assigned to a CVec2 global spilled through the stack; assign x and y separately.
- A pointer-to-member pin (PIN_METHOD style address-taken use of CFeTexDict::Free) in the driver forces standard thiscall; omit it when the original passes this on the stack (CONV_STACK_THIS), and call the member directly.
- Moving the declaration of `list` before `block` in an out-of-line Free moved the first param (mem) to the stack: order of first uses decides EAX/ECX params.

Split corrections: none.

Merge items for header owners
- include/net/netsession_min.h: added CNetPlayer::Func_1B6E10(), Func_1B73F0(int,int), Reset(int). Suggest changing CNetPlayer::m_outSlots[23] to [24] (0x26C..0x4AC; Reset's loop writes 24 entries; pad494 then disappears) and naming +0x0C (owner), +0x14 (char m_addr[16]), +0x24/+0x28 (ints, set to -1).
- include/cg1/twod.h: added g_2dTexelBias (CVec2 at 0x4A1AF8), Set2DTextureOutOfLine, Set2DTexelBias. The globals g_2dTexelBias needs a definition in the real build (0x4A1AF8/0x4A1AFC = 0.1f after Flush, set to 0.1f by 0x1C6xxx, zero in init).
- New include/cg1/netpeers.h (SPeerSlot 0x90, SPeerTable, SPeerMsg, SetPeerValue, OnPeerMsg). Created by me; no other owner.
- CFeTexDict::Free is defined non-inline in src/cg1/render2d/render2d_006.cpp (the game marks it inline); the harness stand-ins in harness/frontend/widgets/feheap.standins.h remain the inline version.

Files created: src/cg1/online/online_001.cpp, harness/cg1/online/online_001.drv.cpp, src/cg1/render2d/render2d_006.cpp, harness/cg1/render2d/render2d_006.drv.cpp, include/cg1/netpeers.h.

Proposed config/symbols.csv rows
0x001B6840,SPeerSlot::Reset,function,custom(eax=this ecx=id),medium,p3_cg1,resets one 0x90-byte peer slot; id stored at +0x14
0x001B6BC0,SPeerTable::ResetAll,function,custom(eax=this),high,p3_cg1,Reset(-1) on 8 slots
0x001B6B00,OnPeerMsg,function,cdecl,medium,p3_cg1,sets slot+0x58=1 for msg->id (no direct callers)
0x001B6DB0,CNetPlayer::Reset,function,custom(esi=this eax=owner),medium,p3_cg1,clears record and message slot tables (NONMATCHING)
0x001B6E10,CNetPlayer::Func_1B6E10,function,custom(esi=this),low,p3_cg1,per-player pump called from CNetSession::Func_1B7EB0
0x001B73F0,CNetPlayer::Func_1B73F0,function,custom(esi=this edi=state; ret 4),high,p3_cg1,sets m_inSlots[i].m_04 of the slot whose state matches
0x001B7420,SetPeerValue,function,custom(edx=table esi=value edi=id),high,p3_cg1,peer slot +0x18 = value
0x001C6AF0,Set2DTextureOutOfLine,function,custom(esi=tex),high,p3_cg1,out-of-line Set2DTexture
0x001C8650,Set2DTexelBias,function,cdecl,high,p3_cg1,flushes then writes g_2dTexelBias
0x004A1AF8,g_2dTexelBias,data,,medium,p3_cg1,CVec2 UV bias (0.1f after the 2D setup)

Context pack issues
- 0x1B6840 (callee of 0x1B6BC0) was shown with no decl/stand-in and no disassembly; had to disassemble it by hand. Pack could include disassembly of undecompiled same-TU callees (at least when small).
- 0x1B6E10 likewise (needed only its register convention: this=ESI).
- The pack did not say the existing stand-ins of FindFreeSlot/FindPlayer/FindPlayerSlot (harness/frontend/online/*) are the real bodies; I found them by grep.
- Callers' stand-in note "keeps EAX" for 0x1B6840 hid the fact that it clobbers ECX/EDX; needed the real body.
