p79_game report

va | size | status | attempts | note
0x00027500 | 0x155 | MATCH | 4 | C_vt_003A99A8::Func_27500 (pack said 0x170; real end 0x27655, jump table follows). Needed PIN_METHOD in drv (slot 25 of 3 other vtables), stand-ins for ScoreMarkMet/Func_197EA0/197D20/197BE0 copied from gamemodes_013.drv.cpp; removed the old Func_27500 stand-in from gamemodes_007.drv.cpp. TU now 39/45 (OnV21, ResetForRace, 273F0 etc. were already NONMATCHING).
0x00016D00 | 0xf1 | NONMATCHING | 3 | CRaceObj::ShutdownRace; only order differs: orig loads flow0 vptr before the byte store [edi+0x2e1d8]
0x00016EF0 | 0x16f | NONMATCHING | 4 | CRaceObj::UpdateFrameFlags; orig pops EBX after the app test and uses EBP for the -1 constant; ours EBX/EDI
0x000170B0 | 0xe4 | NONMATCHING | 1 | CRaceObj::FrameService; cmp [edi+0x2e1dc],-1 position / dt spill order differ (near miss, permuter candidate)
0x00015900 | 0x155 | NONMATCHING | 4 | ConstructPlayerFlow (free fn, this=ECX); store clustering/register hoisting differs
0x00015790 | 0x16f | NONMATCHING | 3 | ConstructRaceObj (free fn, this=ESI, returns this) = CRaceObj::CRaceObj; same clustering problem
gameobj TU: 15/20 matched, the 15 previously matching still MATCH (progress.py gameobj).

New rules / observations
- A virtual-slot function (address in vtables of other classes) called directly from a harness caller needs PIN_METHOD, otherwise LTCG gives it a custom convention (ret 8 and regs instead of ret 0x10).
- Stand-in with `bool flag` in AL plus `a` in ECX: use flag first in an int expression (g_s3 = (int)b + flag), then `g_s = g_s2 << (int)a` (ECX); a late use pushes flag to the stack.
- Vtable-store constructors: stores of external-symbol or raw-constant vtable words get clustered and hoisted into registers by the compiler (value used >=2 times), while the original emits plain imm stores in address order. Not solved; likely originates from separately inlined member constructors.
- 0x1CFF7A = import thunk MmFreeContiguousMemory (xboxkrnl #171, stdcall); the three audio buffers at 0x3FA6AC/B0/B4 are freed with it.
- 0x16D00 stream release: ((IDirectSoundStream*)g_soundMgr.m_musicStream)->Release() compiles to mov ecx,[eax]; push eax; call [ecx+4] (matches).
- virtual call on global needs a pointer local to stay virtual (CSoundMgr *m=&g_soundMgr; m->DisableEffects()) - matched the vcall.

Split corrections: none. (0x27500 size is 0x155, not 0x170.)

Merge items (header owners)
- include/game/raceobj.h: added CRaceObj::FrameService/ShutdownRace/UpdateFrameFlags (decls only). Fields +0x2E1E0 (pause request), +0x2E1ED/EE (screen saver flag), +0x2E20C/10 (frame counter, frame dt), +0x2E18C/90 text banks, +0x2E1D8 still padding, accessed via RaceField<>.
- include/game/gameobj.h: added g_entityClockFlag (0x60EA28), g_audioLockState (0x3FA69C), g_audioBufA/B/C (0x3FA6AC/B0/B4), ConstructPlayerFlow, ConstructRaceObj.
- include/race/playerflow.h: CPlayerFlow::Tick(float) 0x167940 (this=ESI, ret 4).
- include/render/graphicsmgr.h: CGraphicsManager::Func_2EE70 (this=ESI). include/net/netsession_min.h: CNetSession::Func_FCB30 (this on stack, ret 4). include/audio/vehicleaudiomgr.h: CVehicleAudioMgr::Func_13EF40 (this=EAX).
- src/game/gameobj.cpp uses raw vtable addresses (VT macro) in the two constructors; real vtable symbols should replace them when the member classes are typed. gameobj.cpp also declares extern "C" MmFreeContiguousMemory itself.
- harness/game/gameobj.drv.cpp / standins.cpp: new stand-ins for Abort, Func_2EE70, Stop, Func_1CA620, PauseVoices, DisableEffects, Slot1, EntityMgr_ResetEffects, Func_FCB30, Func_13EF40, CStateMachine::Shutdown, CPlayerFlow::Tick/Shutdown, CInput::SetRumbleEnabled, MmFreeContiguousMemory, IDirectSoundStream_Pause. (If another harness includes src/game/gameobj.cpp it needs these too.)

Proposed symbols.csv rows
0x00015790,ConstructRaceObj,function,custom(esi=this),medium,p79_game,CRaceObj ctor body (vtable stores; calls 0x15900 x2); returns this
0x00015900,ConstructPlayerFlow,function,custom(ecx=this),medium,p79_game,CPlayerFlow vtable stores (inlined member ctors)
0x00016D00,CRaceObj::ShutdownRace,function,custom(edi=this),medium,p79_game,leaves race: aborts loads/music/audio engine/flows; state=3
0x00016EF0,CRaceObj::UpdateFrameFlags,function,custom(esi=this),medium,p79_game,pause/resume bookkeeping (+0x2E1E0/+0x2E1E4 requests)
0x000170B0,CRaceObj::FrameService,function,custom(edi=this),medium,p79_game,per-frame net event + sound service + player flow Tick
0x00027500,C_vt_003A99A8::Func_27500,function,thiscall,high,p79_game,OnV25 rule check kinds 1..6
0x00167940,CPlayerFlow::Tick,function,custom(esi=this; ret 4),low,p79_game,per-frame flow update (not decompiled)
0x0002EE70,CGraphicsManager::Func_2EE70,function,custom(esi=this),low,p79_game,not decompiled
0x000FCB30,CNetSession::Func_FCB30,function,stdcall-this-on-stack,low,p79_game,not decompiled
0x0013EF40,CVehicleAudioMgr::Func_13EF40,function,custom(eax=this),low,p79_game,not decompiled
0x001CFF7A,MmFreeContiguousMemory,import-thunk,stdcall,high,p79_game,xboxkrnl ordinal 171
0x0060EA28,g_entityClockFlag,data,bool,medium,p79_game,race-clock running latch (byte after g_raceClock fields)

Pack gaps
- Pack named 0x170B0 CSoundMgr::Service; it is a CRaceObj method (CSoundMgr::Service is inlined in it).
- 0x16EF0 callee 0x2F575B is IDirectSoundStream_Pause (not named); 0x1CFF7A is MmFreeContiguousMemory; neither named in pack.
- Pack gave 0x27500 size 0x170; real 0x155 (note was printed).
- ctxpack ctor classification: pack has no way to mention vtable symbols for 0x15790/0x15900 (all "?" rdata dwords); a vtable-name lookup would help.
