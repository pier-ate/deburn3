p46_hot report (6 assigned: 2 MATCH, 1 NONMATCHING, 3 not attempted; tool-call budget ran out)

va         | size  | status         | attempts | note
0x000FC9F0 | 0x13d | MATCH          | 7        | CNetSession::Func_FC9F0, src/net/netsession.cpp. TU 9/11 (the 2 others were NONMATCHING before: FCC90, FD400).
0x00029970 | 0x14e | MATCH          | 1        | C_vt_003A9528::V02 (slot 2), src/gamemodes/gamemodes_013.cpp (copy of the 0x289D0 shape). TU 60/71 (was 59/70).
0x00087900 | 0x1cb | NONMATCHING    | 6        | CMaskScreenView::Init. Body written (kept under #if 0 in src/frontend/screens/screens_026.cpp, FUNCTION line annotated). Enabling it changes its 6 callers' convention and regresses them (11/12 -> 6/12), so the existing harness stand-in for Init stays and the TU is back to 11/12 (Init itself shows "differs" = the stand-in).
0x000ABB90 | 0x1df | not-attempted  | 0        | needs stand-ins for 0xCE080/CE140/CE200/CE250/CDF80 (C_vt_003AB5A8 methods, no decl), CInput::GetPads loop; C_vt_003AC0F0 driver exists.
0x0009FC20 | 0x208 | not-attempted  | 0        | CB3OnlineLobbyPage::UpdateKeyboard (COnlineScreen3ABF34::ShowRows, this=ESI). Callees need alignment stand-ins (alignscan lists 7 aligned callees).
0x0007EC80 | 0x20a | not-attempted  | 0        | C_vt_003AC09C::Slot0; screens_019 driver has only ResetSaveFlows stand-in, needs a full set (same menu-key ladder as 0xABB90).

New matching rules
- 0xFC9F0: a hand-inlined library inline (CBuddyClient::Destroy body) is written as field accesses; typed pointers to the two freed fields (`void **p = (void**)(base+0x91B8); free(*p); *p = 0; if (*q) {...}`) gave the original "store zero before loading the next field" order; plain `*(int*)(base+off)` casts gave load-first. Local named pointers to the fields fixed it.
- Xbox kernel import call (`call dword [0x36b8ec]`, KeWaitForSingleObject, 5 stdcall args): declare `extern "C" __declspec(dllimport) long __stdcall KeWaitForSingleObject(...)`; in the harness provide `__imp__KeWaitForSingleObject@20` with `#pragma comment(linker,"/alternatename:__imp__KeWaitForSingleObject@20=_g_keWaitImp")` + a global pointer variable and an escape array holding its address (without the escape LTCG hoisted the load into EDI and stole the register).
- The D3D__pDevice declaration comes from the XDK d3d8.h (extern "C"); do not redeclare it with another type in src.
- Two cdecl stand-ins with the same shape (Crt_2425D0 / Crt_214820) are ICF-folded ("addresses map inconsistently"): give each its own global/extra store.
- Init-type callee (0x87900): when a decompiled callee lives in the same TU as its callers, LTCG re-picks its convention and breaks the callers; check the callers' MATCH before keeping a callee with a bad convention.

Split corrections: none. Note: pack said 0x29970 is 0x170 bytes; the function ends at 0x29abe (0x14e); the rest is the jump table.

Merge items (headers)
- include/gamemodes/gamemode.h: added `virtual void V02();` to class C_vt_003A9528 (slot 2 override, no new slot).
- Func_FC9F0 relies on raw-offset casts (+0x91B8, +0x30E1C, +0x4E0 SPeerLink, +0x984C CBuddyClient, +0x92A8 CXNetLink, +0x94, +0x30E02/03/08/0C) because CNetSession has pads there: header owner may add typed members (m_freeBlock91B8, m_block30E1C, m_peerLink, m_buddy, m_xnetLink).
- CNetPlayer has no virtuals declared; src uses a local `struct CNetPlayerVt { Slot0; Release }` cast (slot 1 = release, vtable 0x3AC6E8).
- CMaskScreenView needs `unsigned short *m_28;` (+0x28 caption pointer; currently in m_pad08).
- Added decls in src/net/netsession.cpp only (Crt_2425D0, Crt_214820 as __cdecl, SD3DWaitView); harness/net/netsession.drv.cpp got stand-ins: Crt_2425D0, Crt_214820, SPeerLink::Close, BuddyApiDisconnect/Flush/Destroy, D3D__pDevice, __imp__KeWaitForSingleObject@20, CXNetLink::Disconnect. Other harnesses that define CNetSession::Func_FC9F0 as a stand-in (C_vt_003AC170, online_standins.h) are unaffected unless they include src/net/netsession.cpp.
- ltcgfull: src/net/netsession.cpp now references the kernel import KeWaitForSingleObject (needs xboxkrnl.lib in the link).

Proposed symbols.csv rows
0x000FC9F0,CNetSession::Func_FC9F0,func,thiscall,likely,p46_hot,frees +0x91B8/+0x30E1C; releases players; closes link; destroys buddy client; resets lobby/transport
0x00029970,C_vt_003A9528::V02,func,thiscall,likely,p46_hot,state machine of the online group C mode (slot 2)
0x002425D0,Crt_2425D0,func,cdecl,likely,p46_hot,free-like CRT release of a block
0x00214820,Crt_214820,func,cdecl,likely,p46_hot,second release function (block at session+0x30E1C)
0x0036B8EC,__imp_KeWaitForSingleObject,data,,likely,p46_hot,kernel import thunk ordinal 159 (called from Func_FC9F0 inlined D3D wait)

Pack gaps (for tools/ctxpack.py)
- 0x36b8ec import was shown as "?; .rdata dword 0x8000009f": ctxpack could resolve kernel ordinals (159 = KeWaitForSingleObject) and say the call is `call dword [imp]` (stdcall import).
- The pack said the harness TU for 0x29970 already had HarnessEntry virtual V02 dispatch (g_mode9528): nothing missing there.
- For 0x87900 the pack did not warn that its six callers are in the same TU and that the existing Init stand-in shapes their MATCH (a "callers share this TU: replacing the stand-in regresses N matched functions" note would have saved 5 runs).
- Only the first ~593 lines of the pack were reachable in one Read (cap 25000 tokens); the pack is 1225 lines.
