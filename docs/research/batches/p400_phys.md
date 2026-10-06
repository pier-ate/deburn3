p400_phys report

va        | size  | status        | attempts | note
0x0012FEE0| 0x81d | not-attempted | 0 | CPartEffects::Func_12FEE0: big reset of a damage/part state (ebx = state, 4-iteration unrolled copy loops with 0x3F8110/20/30 + 0x4A1F70 basis rows, 6 RNG-driven float fills at the top via the x87 CRandom step (g_breakerRandScale), then dozens of zero stores). Needs the state struct laid out first (offsets 0x18c,0x1a0,0x520..0x2d0 rows, 0x4a0.., 0xf00, 0x1010..0x101c). Not decoded within the batch budget.
0x00130C80| 0x84b | NONMATCHING   | 1 | CPartBoxProbe::Func_130C80 (new class, include/physics/partfx.h). Draft body decoded fully (see below). First build: structure, probe calls (0x130B40 with types 8/7/6, outs a5..a8 then a13..a16), MinF clamps, 0.05/0.2/0.1/0.6/0.4 constants all in the game's order; diff cascades from this arriving in EAX (game: EDX, mov esi,edx) and the game hoisting a9/a11 into EAX/ECX in the prologue (ours hoists only ECX).
0x00186030| 0x864 | not-attempted | 0 | corona.cpp, ebx=effects mgr (+0x6457c, +0x64558 RNG), arg = SFxHitCar-like (edi); calls FxPoints180650, AddPoint 0x44ef0, 0x14d2c0, 0x181a80, 0x183140, 0x187e40. Not decoded.
0x00127340| 0x97f | not-attempted | 0 | this=ECX (hull of 16 CVec4 rows at +0x0/+0x40/+0x100/+0x140), one stack ptr (src of 4 floats), box fit from 0x127CC0 family. Not decoded.

Decoded semantics of 0x130C80 (for the next attempt)
- this=EDX (CPartProbe layout +0x10 owner->+0x40->anchors a@+0xE80,b@+0xE90), +0x14 box block (CVec4 rows 0x720..0x870, v7f0.y = height cap), +0x18 state block (floats +0xA4/+0x164/+0x224/+0x264/+0xA70/+0xA7C), +0x28..+0x34 four floats. 18 stack pointers (ret 0x48).
- Copies rows 830/770/870/7b0 to a1/a9/a3/a11 then to a2/a10/a4/a12; sets y of the first set to (row - box*0.5*s).y and of the second to y + s.
- Four 0x130B40 probes type 8 at 0x40AFA0/B0/C0/D0 (CVec4 g_partProbeAxis[4], .data), clamp e1.y/e3.y with MinF(v7f0.y).
- Builds V (v7f0 + v7e0*fa7c, y += (f264-f164)*0.4) and W (v730+v720*fa70, y += (f224-fa4)*0.5), z0=(V.z*.5-b.z)/(a.z-b.z), z1 likewise from W; four stack CVec4 (1,1,z0),(0,1,z0),(1,1,z1),(0,1,z1) (w uninitialised) probed with types 7,7,6,6 into c1..c4; if |c1-c2|<0.05 or |c3-c4|<0.05, re-probe with type 8 and set all .y = a.y; if |c1-c3|<0.2 or |c2-c4|<0.2 nudge z by +-0.1; normalise both edges; two guarded fixups of e2 and e4 (copy e1/e3, y = c.y*0.6 + e.y*0.4).

New matching rules
- (observation) CPartProbe::Func_130B40 gets this=EDX because its prologue hoists two stack pointer args into EAX/ECX first; a sibling whose draft does not hoist the same args takes this=EAX. Hoisting appears tied to how many times the pointer arg is reused in the copy block (game: a9/a11 kept in regs, a1 reloaded from [ebp+8] each time); statement order is the lever to try next.

Split corrections: none seen. Possible: 0x130C80 sits between 0x130B40 and 0x131780; extent matches the pack (ret at 0x1314c8).

Merge items for header owners (all additions to include/physics/partfx.h, "added by p400_phys")
- struct SPartBoxCorners, SPartBoxState, CPartBoxProbe (Func_130C80), extern CVec4 g_partProbeAxis[4] (0x0040AFA0).
- harness/physics/physics_002.drv.cpp: g_partProbeAxis definition, g_bp[16], CallBoxProbe, escape arrays harness_escape3/4.

Proposed symbols.csv rows
0x00130C80,CPartBoxProbe::Func_130C80,function,member-edx-stack18,low,p400_phys,part box corner snap to collision mesh (probes 0x130B40 types 8/7/6)
0x0040AFA0,g_partProbeAxis,data,-,medium,p400_phys,four CVec4 probe fractions passed to 0x130B40 by 0x130C80

Pack gaps
- tryfn prints the full diff of the first TU function (0x127cc0) before the requested one when the TU has many differing functions; the requested function's block is near the end (find it by the status line).
- ctxpack gave no field names for the this/box/state structs of 0x130C80 (had to derive them from offsets and from CPartProbe in partfx.h).
