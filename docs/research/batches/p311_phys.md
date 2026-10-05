Batch p311_phys report (0 matched / 4 attempted / 4 assigned)

va | size | status | attempts | note
0x00129FF0 | 0x212 | NONMATCHING | 4 | CPartFx::Func_129FF0(f, flag, zOut, angleOut): this on stack, ret 0x14 right; calls/vector maths right; register homes differ (game: this=EBX in the index loops, type-4 index only in stack slot [esp+0x18], (b+6)<<6/(b+0x34)<<6 precomputed into EDI/EBX before the first call)
0x00180EE0 | 0x24e | NONMATCHING | 5 | FxSub180EE0: arithmetic order, constants, inlined TransformPoint/TransformDirection and call set-up match; game reuses EAX for the block pointer (byte count in AL, fx in ECX); scalar spill slots intensity/k swapped
0x00129040 | 0x255 | NONMATCHING | 5 | CPartFx::SetPartMatrix: only stack slots differ (m_50 copy / m_60 copy + PartMatrix row temp mirrored 0x10<->0x20) plus one xmm load order in the part==3 arm
0x00128D40 | 0x27c | NONMATCHING | 4 | CPhysicsDebug::GetBox: stream/layout/min-max asm right; pos in xmm1 and scale in xmm0 in the game (we swap); model pointer copied to EDX/EDI around the anchor sums in the game

New matching rules
- #pragma inline_depth(0) turns CVec4::operator= / CMatrix copies into calls: inside such a function copy with `.v = x.v` (movaps) and use copy-construct only where the game shows four integer moves (SetPartMatrix).
- A min/max pair of corners spilled as `mov [esp+0xc],eax; mov esi,[esp+0xc]; mov edi,[ebp+8]` = hand asm naming the stack param `out` (edi from the param's stack home) and a spilled local pointer (esi): HAND-ASM block in GetBox (same family as ClampToBounds 0x1292B0).
- GetBox is CPartFxEnd::PartAnchor(wide, fromModel=true) open-coded for parts 0/1 (wide: ent[3]/ent[7], *0.4) and 4/5 (ent[0]/ent[6], *0.5), then ext.z = a.z and for 4/5 ext.y = (pos.z - a.z)*0.5 + pos.y (the game really mixes z into y).
- Float literals checked against .rdata by hex (0.00010001f, 0.11111111f, 1.1f, 0.15f, 14.1f, 9.0f, 1.4f, 0.9f, 1.5258789e-05f all exact).
- Slot assignment of two same-size CVec4 locals / two float spills did not follow declaration order in either direction (SetPartMatrix a/b, corona k/intensity); not solved.

Split corrections: none. Sizes: the pack's 0x270 for 0x129040 is 0x255 (ends 0x129295; jump table at 0x129298 follows); GetBox is 0x27c (table at 0x128FBC).

Merge items (include/)
- include/physics/partfx.h: added `float CPartFx::Func_129FF0(float f, unsigned char flag, float *zOut, float *angleOut);` (this on stack, ret 0x14).
- src/physics/physics_002.cpp now includes physics/physicsdebug.h and vehicle/collisionhull.h (the latter not needed in the end; harmless).
- New externs (definitions needed in the final link; harness driver defines them): g_boxScaleDefault 0x40AEE0, g_boxScale6 0x40AEF0, g_boxScale45 0x40AF00, g_boxScale23 0x40AF10, g_boxScaleB 0x40AF20, g_boxScaleB6 0x40AF30, g_boxScaleOne 0x40AF90, g_partAngleAxis 0x40AF70 (all CVec4 .data).
- harness: removed stand-ins CPartFx::SetPartMatrix (physics_002.standins.cpp) and FxSub180EE0 (corona.drv.cpp) because src now defines them.
- New view struct SFxRacerSmoke / SFxSmokeBlock local to src/physics/corona.cpp (racer +0x10 matrix, +0x50 block, +0x64 float, +0x10BC int; block +0x1684 points, +0x16B4 count).

Proposed symbols.csv rows
0x0040AEE0,g_boxScaleDefault,data,,low,p311_phys,CVec4 (0.2 2 0.5 0) GetBox scale
0x0040AEF0,g_boxScale6,data,,low,p311_phys,CVec4 (0 0.5 0 0) GetBox part 6
0x0040AF00,g_boxScale45,data,,low,p311_phys,CVec4 (0.75 2 0.6 0)
0x0040AF10,g_boxScale23,data,,low,p311_phys,CVec4 (0.75 1 1 0)
0x0040AF20,g_boxScaleB,data,,low,p311_phys,CVec4 (0.9 0.9 0.9 0)
0x0040AF30,g_boxScaleB6,data,,low,p311_phys,CVec4 (0 0.7 0 0)
0x0040AF70,g_partAngleAxis,data,,low,p311_phys,CVec4 (0 1 0 0) axis for SignedAngleAbout in 0x129FF0
0x0040AF90,g_boxScaleOne,data,,low,p311_phys,CVec4 (1 1 1 1)
0x00129FF0,CPartFx::Func_129FF0,function,thiscall-stack-this,low,p311_phys,ret 0x14
0x00128D40,CPhysicsDebug::GetBox,function,thiscall,medium,p311_phys,part=EAX this=ECX out stack ret 4

Context pack gaps
- Pack gave no hex values for the .data scale vectors (had to xbedata them) and no parameter list for 0x129FF0 (derived from the caller's pushes).
- tryfn prints every function's diff, with a function's diff BEFORE its header line; build/agent_p311_phys/d.sh extracts one (suggest a --only/--func filter in tryfn.py; harness.py --only did not filter).
- Pack lists hex-pool floats only as decimals; a literal check script would help.
