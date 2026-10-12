p561_promote report: 6 drafts assigned (7 functions incl. 0x107950); 6 now harness-visible NONMATCHING ("differs"), 1 kept under B3_MVP (0x1407B0, costs two neighbours). None MATCH. No TU count dropped (each re-run with --force after its last edit).

va       | draft                                   | outcome | runs
0x122830 | CVehicle::Func_122830                   | PROMOTED, "differs" (?Func_122830@CVehicle@@). Removed #ifdef; driver got HarnessEntry122830 + /FORCE:UNRESOLVED. | 1
0x107950 | Mvp_Func_107950 -> BoxContactTriangles  | PROMOTED, "differs" (?BoxContactTriangles@@; renamed per symbols.csv; CONV_STACK on all ten params as the old stand-in; stand-in removed from C_vt_003B1188.standins.cpp; playercarrumble.cpp declaration/call renamed). | 1
0x120F30 | Mvp_PoolCarUpdate_120F30 -> PoolCarUpdate | PROMOTED, "differs" (?PoolCarUpdate@@, free __fastcall(self, int, dt); the real slot is C_vt_003B11EC::V00 whose driver stand-in stays for the vtable). Driver calls it, /FORCE:UNRESOLVED. | 1
0x1407B0 | CSfxPlayer::PlayAward                   | KEPT under B3_MVP. Made harness-visible (driver PlayAwardAligned call re-enabled): TU 42/50 -> 40/50, CSfxPlayer::Play 0x141010 and one more go to "differs" (the zero constant: game keeps 0 in EAX, ours in EBX; sub esp,0x50 frame the same). Reverted; comment in src updated. | 1
0x063050 | CFeFade::Func_63050                     | PROMOTED, "differs" (?Func_63050@CFeFade@@). #ifdef B3_MVP now ends before it (Func_60570 stays an MVP draft; its prototype and the includes/externs 63050 needs are repeated outside the block). Driver calls it after Reset(). | 1
0x1AA720 | CEntityMgr::Func_1AA720                 | PROMOTED, "differs" (?Func_1AA720@CEntityMgr@@). Removed #ifdef; CONV_STACK_THIS() added (this on the stack, ret 4); driver HarnessEntry9; driver already had /FORCE:UNRESOLVED. | 1
0x0FC710 | CNetSession::Func_FC710                 | PROMOTED, "differs" (not iterated). The 0x278-byte body was written from the disassembly: phase test; voice route follows the headset (VoipLocal bit 6 -> VoipControl 'spkr', SpkR/Mic masks when leaving mode 2); two floats 0x478928/0x468924 = 50.0; m_30D98 += frame time; wrap-aware clock offset m_30DD4 (the 0x55555555/0xAAAAAAAA rule of Func_FD400); m_clockStart; receive pump 0x1B7EF0 when state 0x17; NetConnIdle; per-player Func_101C90; lobby Vfn02; buddy flush + BuddyApiUpdate 0x211690; headset presence -> BuddyApiSetPresence 0x211750; NetPollLobbyPeer 0xFD830. The old NetSession_FC710_InGame trap is gone. Driver: call + /FORCE:UNRESOLVED. | 1

TU counts (before = after):
 traffic/C_vt_003B1188   14/28 = 14/28
 traffic/traffic_001      8/13 = 8/13
 physics/physics_002     15/58 (includes the src via standins; unchanged-looking, no baseline taken)
 vehicle/crashprops      13/21 (same)
 vehicle/playercarrumble 24/58 = 24/58
 audio/C_vt_003AD188     42/50 = 42/50 (after revert)
 frontend/loadscreen     35/44 = 35/44
 frontend/widgets/widgets_007 3/17 = 3/17
 debug/entitymgr         24/39 = 24/39
 net/netsession          14/24 = 14/24
 frontend/online/C_vt_003AC0F0 12/17 (includes AD188, after revert)

Files changed (full list):
 src/traffic/C_vt_003B1188.cpp, harness/traffic/C_vt_003B1188.drv.cpp, harness/traffic/C_vt_003B1188.standins.cpp
 src/vehicle/playercarrumble.cpp (rename only)
 src/traffic/traffic_001.cpp, harness/traffic/traffic_001.drv.cpp
 src/audio/C_vt_003AD188.cpp (comment only after revert), harness/audio/C_vt_003AD188.drv.cpp (comment only after revert)
 src/frontend/loadscreen.cpp, harness/frontend/loadscreen.drv.cpp
 src/debug/entitymgr.cpp, harness/debug/entitymgr.drv.cpp
 src/net/netsession.cpp, harness/net/netsession.drv.cpp

New rules:
 - A draft that is a vtable slot can be promoted as a free __fastcall function (Mvp_ name dropped) when the vtable class keeps its harness stand-in V00: PoolCarUpdate 0x120F30.
 - A this-on-stack member draft needs CONV_STACK_THIS() in the body (0x1AA720) to keep the stack convention under LTCG.
 - Moving the end of an #ifdef B3_MVP block up to a draft: repeat the includes/externs the draft needs after the #endif (loadscreen.cpp, Func_63050); a callee left as an MVP draft just needs a prototype with /FORCE:UNRESOLVED.
 - PlayAward 0x1407B0 still costs 0x141010 + one more when visible (p326 finding reconfirmed): leave it MVP until the Play zero-register issue is solved.

Notes for the MVP link: Func_FC710 now calls Func_1B7EF0/101C90/FD830 (src-defined) and BuddyApiUpdate 0x211690 / BuddyApiSetPresence 0x211750 / g_net478928 / g_net468924 (VA-suffixed names, not defined in src: they resolve through the usual blob/map path or become traps). tools/smoke_golden/*/golden.json still list ?NetSession_FC710_InGame@@YAXPAUCNetSession@@@Z as an expected trap; it no longer exists (the coordinator should refresh the goldens).

Proposed symbols.csv rows:
0x00211690,BuddyApiUpdate,func,"stdcall(ref) ret 4",low,p561_promote,"called after BuddyApiFlush from CNetSession::Func_FC710 0xFC938 when the buddy client exists; name from the call site"
0x00211750,BuddyApiSetPresence,func,"stdcall(ref, presence) ret 8",low,p561_promote,"called from CNetSession::Func_FC710 0xFC978 when the headset flag changes (m_presence at buddy+0x11C = session+0x9968)"
0x00478928,g_net478928,data,float,low,p561_promote,"set to 50.0 (0x3B16B8) by CNetSession::Func_FC710 every frame"
0x00468924,g_net468924,data,float,low,p561_promote,"set to 50.0 (0x3B16B8) by CNetSession::Func_FC710 every frame"
0x00120F30 note: symbols.csv already names it C_vt_003B11EC::V00; its draft is now the free function PoolCarUpdate (traffic_001.cpp); 0x00107950 BoxContactTriangles is now the real src name.

Merge items: none (no shared header changed). Split corrections: none.

Context-pack gaps: no pack existed for this task; the rest was found by grep: which other harness TUs compile each src file (C_vt_003B1188.cpp: physics_002.standins, traffic_001.standins, crashprops.p187; traffic_001.cpp: playercarrumble.standins; entitymgr.cpp: playercarrumble.standins; loadscreen.cpp: widgets_007.setup; C_vt_003AD188.cpp: C_vt_003AC0F0).
