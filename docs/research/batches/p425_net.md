Report p425_net (netsession.cpp 7 functions, radialblur.cpp 1 function)

va | size | status | attempts | note
0x000FC3D0 | 0x4d | NONMATCHING | 5 | session ctor body (CNetSession::Func_FC3D0, this=EBX, returns this). Ours: this on stack (ret 4), vector-ctor loop expanded into per-element ctor calls, outer loop rotated
0x000FCB30 | 0x59 | NONMATCHING | 5 | game walks one pointer (player+0xC) and does `lea eax,[esi-0xc]` once for both NetPlayerRemoveSlot calls (callee keeps EAX); ours has two induction variables and this on the stack
0x000FD6B0 | 0x59 | NONMATCHING | 2 | only the lobby slot-19 call set-up differs (game loads vptr before the six pushes; session stores sit between pushes)
0x000FCB90 | 0x5c | MATCH | 3 | now returns bool true (AL kept from the flag store); header + 2 stand-ins updated
0x000FDAC0 | 0x7f | MATCH | 1 | real body replaces the m2 stand-in
0x000314F0 | 0xc3 | MATCH | 1 | radialblur.cpp: PrepareTrafficView(view=EDI, flags pushed, ret 4)
0x000FCD60 | 0x119 | MATCH | 3 | needed the CNetClockSync::Func_1B8820 stand-in with this=EDI (extra local gets ESI), g_activeScreen escaped; the old driver stand-in removed
0x000FD490 | 0x1c9 | NONMATCHING | 3 | lobby player callback (9 stack args, cdecl, address-taken from FD6B0). Register homes (session EBP vs EDI) and address folding of the strcpy destinations differ; logic/ops agree

Counts: 4 MATCH of 8 assigned (FCB90, FDAC0, 314F0, FCD60); 4 NONMATCHING. TU netsession 10 -> 13 matching of 22 entries, radialblur 14 -> 15/27. progress.py re-run for netsession, radialblur, gamemodes_009/011/013, worldtime: no previously matching function lost.

New matching rules
- A callee that the caller reuses EAX across (game: `lea eax,[esi-0xc]` once, `mov ecx,3`/`mov ecx,2`, same EAX) needs a stand-in that does not call out and leaves EAX alone (a short loop over the player, no g_fp()).
- A register `this=EDI` stand-in (CNetClockSync::Func_1B8820): add a local int loaded before the first opaque call and used in three sums afterwards; it takes ESI and `this` stays in EDI. With it 0xFCD60 flipped from DIFF to MATCH (ours had `push esi; mov esi,eax`, game `push edi; mov edi,eax`, i.e. the callee's clobbers decide which register is saved).
- A `mov al,1` shared by two arms that each store AL into a flag byte (no caller use) = the function returns bool true: `bool ready = true; m_flag = ready; return ready;` per arm (0xFCB90).
- `lea reg,[x]` + `__thiscall` is rejected by VC7.1 in function-pointer typedefs (C4234): call a vtable slot through a never-constructed view class with N dummy virtuals then the real signature (SLobbySlot19View, SListenerSlot32View in netsession.cpp).
- A vtable static `extern "C" const void *const vtbl_X[]` defined in a harness needs the `extern` keyword (const gives internal linkage) or LNK2001.

Split corrections
- 0x314F0 lives in radialblur's range (0x2EBE0-0x32020) but is a traffic renderer helper (called by 0x1A4710 CTrafficWorld::Render and 0x1AB02A). src/world/trafficmodels.cpp already has an inlined static copy (PrepareModelView); tu_split should probably assign 0x314F0 (and likely the 0x31xxx neighbours around it) to the traffic model TU. Left in radialblur.cpp as told.
- config/tu_split.csv lists 0xFD490 inside netsession; it is a callback and has no direct callers.

Merge items (shared headers, additions/changes)
- include/net/netsession_min.h: added `CNetSession *Func_FC3D0();`; CHANGED `void Func_FCB90()` to `bool Func_FCB90()` (stand-ins updated in harness/app/worldtime.standins.cpp:210 and harness/gamemodes/modec.v02.standins.h:99; src callers ignore the result).
- include/net/recentplayers.h: NEW (CRecentPlayers view, identical to src/net/net_017.cpp's private struct; net_017.cpp could include it).
- include/render/radialblur.h: added `void __stdcall PrepareTrafficView(char *view, char *flags);`.
- harness/net/netsession.m2.cpp: removed the Func_FDAC0 stand-in (real body now in src). harness/net/netsession.drv.cpp: removed the Func_FCD60 stand-in; added g_fe_5A3759/5A375A, vtbl_3AC7CC/6F8/6E8 stand-ins, g_activeScreen escape, calls to the new targets. New: harness/net/netsession.p425.cpp, harness/net/netsession.vctor.nogl.cpp, harness/render/radialblur.frustum.cpp.
- 0x4D5370 is named both g_activeScreen (netsession.cpp, compared with g_lobbyScreen) and g_session (CSnapSession *, netsnapshot.h); 0xFCD60 reads +0x1B8 of it and calls vtable slot 32 (host changed). One of the two names is wrong; I used g_activeScreen to avoid a second definition.
- src/net/netsession.cpp: FC3D0 declares extern "C" vtbl_3AC7CC/vtbl_3AC6F8/vtbl_3AC6E8 outside B3_MVP (the B3_MVP block still has the same declarations; identical, harmless). The 0xFC3D0 draft is real code but nothing in the MVP link calls it (static init block in B3_MVP does the same job).
- MVP note: SNetMsgEntry ctor in netsession.cpp is a volatile self-copy so the vector ctor call survives; it is NOT the game's 0x1A9C40.

Proposed symbols.csv rows (addresses not yet in the file)
0x000FC3D0,CNetSession::Func_FC3D0,function,custom(this=EBX),likely,p425_net,session constructor body: vtables of link/lobby/8 player records; returns this
0x000FD490,LobbyPlayerCallback,function,cdecl-9-stack-args,likely,p425_net,lobby player-list callback registered by 0xFD6B0 (slot 19); no direct callers
0x000314F0,PrepareTrafficView,function,custom(view=EDI;flags=stack ret 4),likely,p425_net,frustum test of a traffic car view sphere into view+0x5B and wheel/part state-3 flag at flags+0x1022

Context pack gaps
- Pack said 0xFC3D0 and 0xFD490 have no names/decls; 0xFD490's stack param list was not given (derived by hand: 9 dwords, p3 and p8 are bools, p9 = session; p6 byte 3 is read as a byte).
- The pack's callee table did not say which callees have NO stand-in in this TU's harness (all of 1B79C0, ResetMessages, UnregisterAll, 1B88F0, 1B8820, 1B8CE0, 1B7AB0, 1B7D80, FindPlayer, 1B86A0, CRecentPlayers::Add, SPeerSlot::Reset, NetPlayerRemoveSlot needed new ones); it listed stand-ins of other TUs.
- tryfn prints each function's diff BEFORE its status line (easy to misread).
- CRecentPlayers has no header; Vfn19 / listener slot 32 signatures were not available.
