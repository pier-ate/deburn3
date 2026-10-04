p84_world report (src/world/trafficmodels.cpp; progress.py trafficmodels: 24/32, was 20/26 -> no regressions)

va | size | status | attempts | note
0x001A4490 | 0xa2 | MATCH | 3 | FindDriverInBatch(pos=ECX, batch=ESI); index form (&batch->matrices[i]); pointer-walk and hoisted-splat variants differ
0x001A55D0 | 0xa2 | NONMATCHING | 7 | CGlowModelRef::Streak; same instructions, scheduling of stack-arg loads and EAX/ECX/EDX homes differ
0x001A0F50 | 0xaa | MATCH | 1 | TrafficCarGap(self=ECX, other=EDX) free function; uses CVec4::Length
0x001A33B0 | 0xb9 | MATCH | 1 | CTrafficWorld::StepLaneChoice(value, idx) this=ESI
0x0019FEC0 | 0xba | MATCH | 2 | TrafficCarJitter(car=EAX); needs ClampF (not MinF(MaxF)), g_breakerRandScale (not kRandScale)
0x001A1000 | 0xd2 | NONMATCHING | 6 | CarCheckLane moved from stand-in to src; XMM numbering differs (p0 XMM1/const XMM2 vs orig XMM0(+copy XMM2)/XMM1)

New rules
- ClampF (core/maths.h) reproduces `movss [esp]=hi; movss [esp+4]=lo; fstp r; maxss lo; minss hi` clamp tails; MinF(MaxF()) does not.
- Random*scale in this TU is the data global g_breakerRandScale 0x54F46C (fmul [mem]), not the header static kRandScale.
- fxtypes.h cannot be included together with physics/corona.h (SFxCar redefinition, g_laneKeys conflict): extern g_breakerRandScale locally.
- Loop over rows with a base at row[1] (offsets -0x10/0/+0x10) is the compiler's strength reduction of matrices[i]; write index form.

Split corrections: none.

Merge items (include/ additions)
- include/world/trafficnode.h: FindDriverInBatch, CGlowPoint/CGlowModel/CGlowModelRef::Streak, TrafficCarGap, TrafficCarJitter.
- include/world/trafficnet.h: CTrafficWorld::StepLaneChoice declaration.
- src/world/trafficmodels.cpp needs a real definition of `SFxGlowOwner g_fxGlowOwner` (0x5A9A00 = g_fx in corona) in the final link; harness defines it in trafficmodels.standins.cpp.
- g_breakerRandScale (0x54F46C) is extern'ed locally in src; harness defines it. New harness file harness/world/trafficmodels.vec.cpp (NormaliseLength from real module); FxGlowStreak stand-in in standins.cpp; CarCheckLane stand-in removed from standins (now real in src).

symbols.csv rows
0x001A4490,FindDriverInBatch,function,custom(pos=ECX;batch=ESI),medium,p84_world,first batch matrix whose 4 plane tests pass else -1
0x001A55D0,CGlowModelRef::Streak,function,thiscall(this=ECX;i=EAX;ret 0xC),medium,p84_world,queues FxGlowStreak for glow point i
0x001A0F50,TrafficCarGap,function,custom(self=ECX;other=EDX),medium,p84_world,gap between two traffic cars
0x001A33B0,CTrafficWorld::StepLaneChoice,function,thiscall(this=ESI;ret 8),medium,p84_world,steps lane/segment byte at +0x363A7+idx
0x0019FEC0,TrafficCarJitter,function,custom(car=EAX),medium,p84_world,m_1C or clamped random

Pack gaps: none significant (g_fx / SFxGlowOwner extern for 0x5A9A00 had no decl; CTrafficRacer.pos at +0x30 identified by me).
