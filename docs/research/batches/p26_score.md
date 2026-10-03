Batch p26_score: 8 MATCH of 10 (0x197680 and 0x19A3E0 NONMATCHING). progress.py score: score.cpp 19/20, score_007 0/1.

va | size | status | attempts | note
0x0019A3E0 | 0x198 | NONMATCHING | 8 | SetupScoreShadow (src/score/score_007.cpp, new + harness/score/score_007.drv.cpp). Light copy, neg, LookAt row copies match. Differs: frame 0xF8 vs 0xB8 (original shares the dir / negation-temp slots with the segment pair a/b), row3 stores scheduled after the car loads in the original.
0x001979E0 | 0x3C | MATCH | 1 | ScoreMarkMet(progress=EAX, racer=ECX), free function
0x00197680 | 0x42 | NONMATCHING | 8 | RegisterNetworkSlam: body/tail identical, prologue regs differ (orig flag=EAX racer=EDX; ours racer=EAX flag=EDX)
0x00190330 | 0x43 | MATCH | 1 | NetFlagSet_A, __stdcall (session on stack, slot=ECX, flag=BL), ret 4
0x00190380 | 0x43 | MATCH | 1 | NetFlagSet_B (+0x4D93)
0x001976D0 | 0x43 | MATCH | 3 | RegisterNetworkTradingPaint (__stdcall, CONV_STACK(arg))
0x00192D20 | 0x49 | MATCH | 2 | ThresholdUpdate (tracker=EAX, v=XMM0), returns the tracker pointer
0x00194550 | 0x4E | MATCH | 1 | ScoreGateCheckA (CRaceProgress* in ESI)
0x00190220 | 0x4F | MATCH | 1 | CSnapshotBuffer::Prepare in score.cpp (real CLock::TryAcquire stand-in in driver)
0x001945A0 | 0x55 | MATCH | 1 | ScoreGateCheckB

New matching rules
- A leaf taking (ptr in EAX, float in XMM0) that the callers read through EAX afterwards: declare it returning the pointer (`T *f(T *t, float v)`): the pointer then arrives in EAX; as a void function it arrived in ECX (0x192D20).
- Callee-pop (ret N) with no `this`: declare the free function `__stdcall`; LTCG still picks register params for the rest (0x190330/0x190380/0x1976D0).
- A scratch param that must stay on the stack (original loads it from [esp+8] before anything else): CONV_STACK(p) in the body (0x1976D0 arg).
- Param-register assignment follows first-use order of the *evaluation* in the body, and the call-argument evaluation is right to left: to give racer EDX and flag EAX, the racer's use must come after flag's; reordering the impl's parameters moves which operand is evaluated first (0x197680 still open).
- Copying a 16-byte block of DWORDs as a local struct assignment (`struct {unsigned v[4];}` via RawAt<T>) gives the four mov-pair copy, with the destination pointer copied to EDX as the original does; four explicit statements gave `mov edx,[g]` first (0x19A3E0).
- `CMatrix m; m = LookAt(...)` (declare, then assign) reads rows through the returned EAX (0x19A3E0 row copies match); the zero/0.005 row3 stores right after it still schedule differently.
- A same-TU gate-check pair (ESI = CRaceProgress) is the CB3Score update; offsets +0x294/+0x2A0/+0x2DC/+0x2E0/+0x2E4/+0x2E8 on the CRaceProgress at racer+0x10D0: CB3Score is CRaceProgress.

Split corrections: none. (CSnapshotBuffer::Prepare 0x190220 lives in score.cpp per tu_split; src/vehicle/vehicle_014.cpp's header comment says it follows FillHeader, fine.)

Merge items (headers; additions only)
- include/game/locks.h: added `extern CLock g_snapBufferLock;  // 0x003F9D24` (driver defines it; the real definition is a game global, no src owner yet). CLock::pad (+8) is the field Prepare copies to snapshot f70.
- include/score/scorenet.h: added `void __stdcall NetFlagSet_A/B(CNetSession*, int slot, bool flag)`.
- NEW include/score/scoreprogress.h: CThresholdTracker (progress+0x598, +0x358, ...; callers 0x195B66, 0x196969, 0x196C2C, 0x196E5C, 0x197294 use `ThresholdUpdate(tracker, v)`), ScoreMarkMet, ScoreGateCheckA/B, RegisterNetworkSlam/TradingPaintInternals (SlamImpl 0x1989A0, TradingPaintImpl 0x1987A0, ScoreLapEvent 0x194600 __stdcall). RegisterNetworkSlam/TradingPaint are free __stdcall functions (CB3Score class not yet declared anywhere); the callers (0x102A86.. in CB3NetworkPlayer::DealWithShuntsAndSlams) pass EAX=1 (bool), EDX=racer, stack = progress, 0.
- NEW include/score/scoreshadow.h: CScoreShadowView (0x60E680 block), SetupScoreShadow, ShadowBeginState (0x43350), ShadowDrawSegments (0x43570: seg2=EAX, seg1=ECX, matrix ptr + 3 floats on the stack, caller-pop), SetAlphaBlendStages (0x43850, already defined in src/render/shadow.cpp, no previous decl), `CMatrix LookAt(const CVec4 &fwd, const CVec4 &up)` overload (0x11A720: it returns the matrix through a hidden stack pointer and EAX; the existing `void LookAt(CMatrix *out, ...)` decl in traffic/carview.h describes the same function differently, whoever defines it in playercarrumble.cpp should pick the hidden-return form).
- New harness files: harness/score/score.gate.cpp (includes the real CrossedGate from score_008 + sphere stand-in); harness/score/score_007.drv.cpp.

Proposed symbols.csv rows (only new addresses)
0x00190220,CSnapshotBuffer::Prepare,function,custom (this=ESI),high,p26_score,matches in harness
0x00190330,NetFlagSet_A,function,stdcall (slot=ECX flag=BL session on stack ret 4),medium,p26_score,ORs 4 or 2 into player record +0x4D8D+slot
0x00190380,NetFlagSet_B,function,stdcall (slot=ECX flag=BL session on stack ret 4),medium,p26_score,same for +0x4D93
0x00192D20,ThresholdUpdate,function,custom (tracker=EAX v=XMM0 returns tracker),medium,p26_score,tracker at progress+0x598 etc
0x001979E0,ScoreMarkMet,function,custom (progress=EAX racer=ECX),medium,p26_score,
0x00197680,RegisterNetworkSlam,function,stdcall (flag=AL racer=EDX stack progress+arg ret 8),medium,p26_score,NONMATCHING
0x001976D0,RegisterNetworkTradingPaint,function,stdcall (flag=AL racer=EDX stack progress+arg ret 8),medium,p26_score,
0x00194550,ScoreGateCheckA,function,custom (score object=ESI),medium,p26_score,uses CrossedGate on +0x294
0x001945A0,ScoreGateCheckB,function,custom (score object=ESI),medium,p26_score,uses CrossedGate on refs[+0x2DC]
0x0019A3E0,SetupScoreShadow,function,custom (view=EAX racerIndex=ECX),medium,p26_score,NONMATCHING; caller 0x1AE9FE passes 0x60E680
0x001987A0,TradingPaintImpl,function,custom (4 stack args),low,p26_score,callee of RegisterNetworkTradingPaint
0x001989A0,SlamImpl,function,custom (EAX + 3 stack args),low,p26_score,callee of RegisterNetworkSlam
0x00194600,ScoreLapEvent,function,stdcall (score object on the stack ret 4),low,p26_score,0x47C bytes, not decompiled
0x003F9D24,g_snapBufferLock,data,,medium,p26_score,CLock taken by CSnapshotBuffer::Prepare (pad +8 = limit copied to snapshot f70)

ctxpack corrections
- 0x192D20: the pack guessed CBoostBar; it is a threshold tracker (progress+0x598), owner pointer at +0x18.
- 0x194550/0x1945A0: 'this' type not given; it is CRaceProgress (CB3Score); callee 0x194600 is stdcall ret 4 (pack showed 'no ret').
- 0x197680/0x1976D0: the pack's callee stack counts (3) omit the unused 4th pushed dword (add esp,0x10 in 0x1976D0); register roles (AL=flag, EDX=racer) were not stated.
- 0x19A3E0: eax is the view at 0x60E680; LookAt returns a CMatrix through a hidden pointer (the carview.h decl is void/out-param).
- Heads-up: harness/ files are included with "common/pin.h", not "harness/common/pin.h".
