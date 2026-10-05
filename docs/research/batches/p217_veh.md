p217_veh report
va | size | status | attempts | note
0x0018D790 | 0x26d | NONMATCHING | ~10 | CModelSlot1::Func_18D790. Frame (and esp,-16, sub 0x14), this=EBX, ctx=ESI, early-out block last all match. Remaining: the game spills the m_19bd!=0 arg of Func_11F890 through a byte at [esp+0x1c] and reloads it as dword (ours keeps it in EBX); flag byte at [esp+0x13] (ours 0x12); load order of m_18c4/m_1920/m_18ca.
0x0018E3E0 | 0x28f | NONMATCHING | 3 | Func_18E3E0(self) stdcall. Structure right but untuned: frame 0xE8 vs 0x104; the game loads the four road points in another order into other slots and loads self into EBX first.
0x00116A10 | 0x29c | NONMATCHING | 8 | StreamDebugCallbackTris, close: game keeps three CVec4 copies at [esp+0x20..0x40] distinct from the colour temp [esp+0x10] (frame 0x44, ours 0x34), XMM3 holds 0.0254 across the y adds, different store order.
0x0010D1C0 | 0x2c7 | not-attempted | 0 | budget; callees 0x10CD10 and 0x10D490 are undecompiled (no stand-ins), many unknown fields.

New matching rules
- A header-inline helper called out of line (CRGBA::Set 0x11F10) needs #pragma inline_depth(0) around the caller, and then even __forceinline functions (CRandom::Int wrapper) are NOT inlined. Write the inlined parts by hand (macro for the RNG step, _mm_mul_ps for CVec4*float, `.v = .v` for CVec4 copies; CVec4::operator= is called out of line under depth 0).
- `// FUNCTION:` must sit directly above the definition, below any #pragma inline_depth line, or tryfn reports `?inline_depth@@: symbol not found`.
- A function whose callers are outside the TU's harness keeps this=ECX only if pinned: PIN_METHOD in the driver (0x18D790 this=ECX).
- `and esp,-16` in 0x18D790 comes from CVec4 copy temps plus out-of-line Normalise (16-class), not from CONV_ALIGN_NEED (a double does not realign); a dead `CVec4 keep; keep.v = m_30.v; m_18e0.v = keep.v;` reproduced it.
- A byte-sized local that is passed as `unsigned short*` to a callee but stored by the game as a dword (`xor eax,eax; mov ax,..; mov [esp+0x18],eax`): declare it `unsigned idx` and cast the address.
- Reading the same table through `seg->m_track->m_nodes[idx]` twice (no cached pointer local) gives the game's reload of [esi+4]/[+8].

Split corrections: none.

Merge items
- include/: none (all new types are local to src/vehicle/vehiclemodel.cpp and src/vehicle/vehicle_006.cpp).
- src/vehicle/vehiclemodel.cpp: CModelSlot1 changed from an empty view struct to a class with virtual slots and fields (src-local); added includes camera/cameratuning.h, vehicle/crashprops.h, vehicle/vtcar.h, render/water.h, core/matrix.h, gamemodes/modes007.h, game/raceobj.h, world/worldenv.h.
- src/vehicle/vehicle_006.cpp: StreamDebugCallbackTris is now `bool StreamDebugCallbackTris(SDebugTri *)` (was void(void) placeholder; only DrawStreamDebug takes its address).
- New global needing a definition for ltcgfull: `float g_debugColour[4]` at 0x5A7F90 (w component is the existing g_debugDisplay5A7F9C); defined only in harness/vehicle/vehicle_006.drv.cpp, plus g_breakerRandScale stand-in there.
- New harness file harness/vehicle/vehiclemodel.p217.cpp (stand-ins KeyAcquire, CRoadSeg::Point, ClearRecordSpeed, CInput::SetLargeHold, LookBasis, NormaliseLook, globals g_pickupState, g_64ACE8, g_race). Driver edits: removed the CModelSlot1::Func_18D790 stand-in, added ALIGN_NEED to the Func_11F890 stand-in, c->Slot1(), Func_18E3E0(a) calls and PIN_METHOD for Func_18D790.

Proposed symbols.csv rows
0x0018D790,CModelSlot1::Func_18D790,function,thiscall,medium,p217_veh,per-frame road-key tracking of the frontend model (slot 1 of vtable 0x3B11C8)
0x0018E3E0,Func_18E3E0,function,stdcall,medium,p217_veh,places the car on the road point between node and next (ret 4)
0x00116A10,StreamDebugCallbackTris,function,cdecl,medium,p217_veh,WalkMesh callback queueing a coloured debug triangle
0x005A7F90,g_debugColour,data,,low,p217_veh,random per-surface debug colour xyz (w=0x5A7F9C)

Context pack gaps
- ctxpack said CModelSlot1 view struct but not that it is src-local with a harness twin; Func_18D790 callers (0x170820 outside TU) needed a PIN_METHOD.
- Pack lacked the CKeyHandle==CRoadSeg identity (KeyAcquire's handle is a CRoadSeg*), and the SRoadPtPair/g_pickupState[4] point-table meaning for 0x18E3E0 (found in ai_016.cpp).
- progress.py counts "x/30" including newly annotated functions; tryfn prints a function's diff BEFORE its status line.
- 0x10D1C0's callees 0x10CD10, 0x10D490 (same TU) have no decls; recommend decompiling them first.
