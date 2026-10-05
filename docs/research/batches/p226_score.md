p226_score report

va | size | status | attempts | note
0x001987A0 | 0x1f7 | NONMATCHING | 3 | TradingPaintImpl: orig pushes a 3rd arg to Func_197F90 (push eax / add esp,4) though the callee never reads it; LTCG drops it in ours. Orig keeps kind/points/boost in two stack slots (sub esp,8), ours has a different spill layout. Operations/order identical.
0x0019A7C0 | 0x212 | NONMATCHING | 3 | CScoreShadowCaster::DrawShadow(fwd,height,fade) this=EAX ret 0xc. Frame 0xdc vs 0xbc (orig shares LookAt result slot with the segments), 1.0 const in XMM2 in orig, ours copies x/k args to temps before pushes.
0x00196BE0 | 0x22e | NONMATCHING | 5 | CalculateScoreForOncoming(p=EDI, dt=XMM1): all but the tail schedule matches: orig stores [258],[25c],[134] then loads movsx level and stores [260]; ours hoists the movsx above the [258] store.
0x00196E10 | 0x22e | NONMATCHING | 5 | CalculateScoreForDrift: same code shape/diff as Oncoming (offsets +0x1c, msg 0x71).
Counts: 0 matched / 4 attempted / 4 assigned. score.cpp still 38 matching (no regression), score_007 0/2.

New matching rules
- Under #pragma inline_depth(0) (needed to out-line Max) a static inline helper like RawAt<T>() is itself an out-of-line call (ours called ext 0x10003ac0 everywhere). Use a local macro (RAWF) or open-coded casts in such functions (ScoreShuntAward already does).
- Reloading `p->m_racer` at each use (no CRacer *racer local) removed an extra EBP register (pts then lands in ESI like the original): with Max out-of-line, a named local for the back-pointer shifts registers.
- Func_197F90 is called with a 3rd, unused stack arg (push [arg]; add esp,4) at 0x1987CE and 0x198B23. Declared 3 params (b, a, arg) in src; LTCG still drops it in our build. Unsolved: why the original keeps it.
- MinF (core/maths.h) reproduces the dead `movss [a]; movss xmm0,[a]; minss xmm0,[b]; movss [r]` chain in 0x19A7C0, including a dead-looking first MinF whose result k is later passed to ShadowDrawSegments.
- Func_197F90 operand order: ECX = first declared (b), EAX = second (a); call it as (this fn's a, this fn's b) from TradingPaintImpl (EAX = b arg, ECX = a arg).

Split corrections: none. (0x19A7C0..0x19A9D2 is inside score_007 0x19A3E0-0x19A9E0 as assigned; 0x19A580 caller is in the same TU.)

Merge items (header owners)
- include/score/scoreprogress.h: TradingPaintImpl return type changed void -> bool (original returns AL=1; both callers ignore it). Harness stand-in in harness/score/score.drv.cpp updated; src/score/score.cpp defines it now (the driver stand-in was removed, PIN_FUNC kept).
- include/score/scoreshadow.h: added struct CScoreShadowCaster (pad/up +0x20/pos +0x30/car +0x40/strength +0x60, DrawShadow) - addition only.
- src/score/score.cpp: Func_197F90 signature gained a trailing unused `int arg` (definition + harness/score/score.drv.cpp k==82 call + decl updated). ISessionScoring gained slots V24..V42 + ScoreScale (slot 43, float).
- New harness stand-in file harness/score/score.p226.cpp (CAIBehaviour::StartFlash, this=ESI mode=EAX); drv.cpp got p226 globals (g_oncoming*/g_drift*/g_trade*) and calls (k==90/91).
- New externs in score.cpp need definitions in the final link (ltcgfull): g_oncomingMinSpeed 0x3F73A8, g_oncomingMinTime 0x3F73AC, g_oncomingBoostRate 0x3F73B0, g_driftMinSpeed 0x3F73B4, g_driftMinTime 0x3F73B8, g_driftBoostRate 0x3F73BC, g_tradeBoost 0x3F742C, g_tradePoints 0x3F7438, g_tradePointsBonus 0x3F7444, g_oncomingAwards[] 0x3F74A0, g_driftAwards[] 0x3F74B0.

Proposed config/symbols.csv rows
0x003F73A8,g_oncomingMinSpeed,data,float,likely,p226_score,30.0 mph threshold for oncoming
0x003F73AC,g_oncomingMinTime,data,float,likely,p226_score,10.0 min accumulated time
0x003F73B0,g_oncomingBoostRate,data,float,likely,p226_score,0.3
0x003F73B4,g_driftMinSpeed,data,float,likely,p226_score,30.0
0x003F73B8,g_driftMinTime,data,float,likely,p226_score,10.0
0x003F73BC,g_driftBoostRate,data,float,likely,p226_score,1.0
0x003F742C,g_tradeBoost,data,float,likely,p226_score,3.0 trading paint boost
0x003F7438,g_tradePoints,data,int,likely,p226_score,25
0x003F7444,g_tradePointsBonus,data,int,likely,p226_score,15
0x003F74A0,g_oncomingAwards,data,int[4],likely,p226_score,100/250/500/1000 by level
0x003F74B0,g_driftAwards,data,int[4],likely,p226_score,100/250/500/1000 by level
0x00196BE0,CalculateScoreForOncoming,function,custom(edi=progress;xmm1=dt),medium,p226_score,NONMATCHING tail schedule
0x00196E10,CalculateScoreForDrift,function,custom(edi=progress;xmm1=dt),medium,p226_score,NONMATCHING tail schedule
0x001987A0,TradingPaintImpl,function,cdecl(a;b;arg;flag) returns bool,medium,p226_score,NONMATCHING
0x0019A7C0,CScoreShadowCaster::DrawShadow,function,custom(this=eax) ret 0xc,medium,p226_score,NONMATCHING

Context pack issues
- Pack said 0x19A7C0's `this` was a CBoostBar guess; it is a score-shadow caster (up +0x20, pos +0x30, car +0x40, strength +0x60).
- Pack listed Func_197F90 as having no stack args; both call sites push a 3rd (unused) dword and pop it.
- TradingPaintImpl's pack convention (stack[+4,+8,+c]) omitted the 4th arg (+0x10) and the AL=1 return.
- Pack listed callees' globals as `g_takedownPointMul+0x8?` guesses; they are separate scalar globals.
