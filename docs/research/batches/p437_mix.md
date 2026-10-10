Batch p437_mix report

va | size | status | attempts | note
0x0019AAC0 | 0x341 | NONMATCHING | 5 | CModelLight::SetColour(int material, const CVec4 *colour), src/world/world_004.cpp (new), harness/world/world_004.drv.cpp (new). Frame 0xfc, this=ECX, callee calls and store set agree; differs in SSE register assignment/scheduling (game keeps `lift` in XMM4, multiplies the cross terms in the other order, 132 diff lines). Tried: inline_depth(0) over body (kills vec inlines), wrapper with inline_depth(0) for CRGBA::Set only (kept), pose pointer reload placement, lift declared later (worse).
0x00102CA0 | 0x32c | NONMATCHING | 7 | ExtractRotationBytes, src/net/C_vt_003AC6E8.cpp (decl replaced by definition; driver stand-in removed). Everything but register homes agrees (129 diff lines, from 166 at worst): the game keeps the clamped row1.z/row2.z/row0.x in XMM5/XMM2/XMM4, ours reuses XMM0 and reads t from memory. Tried: ref clamp, by-value clamp with/without local copies, volatile t stores, t = *m. C_vt_003AC6E8 stays 34/57 (no regression: the 34 matched are unchanged; was 34/56).

Counts: 0 matched / 2 attempted / 2 assigned.

New matching rules
- SetColour (0x19AAC0) = a debug-draw glow quad: cross(up=(0,1,0), pose->dir) normalised with the inlined rsqrt NormaliseFast, scaled by two .data floats 0x41A7A0 (up, 5.0) and 0x41A79C (side, 10.0), plus pose->pos and (0,11,0); strip of 4 vertices (0x20 stride, uv at +0x10, packed colour at +0x18) through BeginDebugDraw/BindShadowTexture/RwXbSetRenderState(0x3D,0x3F)/SetVertexShaderConstant4(0x70,&gm+0x5C0)/RwXbDrawWithState(6,4,v,0x20)/ResetAlphaBlend. g_blendMode+4 (0x4A1D34) is set to 0.25f first.
- To keep a header inline (CRGBA::Set) out of line without inline_depth(0) over a body full of vector inlines: put the call in a `static __forceinline` wrapper defined between #pragma inline_depth(0) / #pragma inline_depth(); the wrapper expands into the caller and Set stays a call (0x11F10 call kept; frame matched 0xfc).
- A member whose original takes this in ECX needs PIN_METHOD in the driver (this arrives in EAX otherwise).

Split corrections: none (0x19AAC0 range 0x19AAC0-0x19AE10 holds the function, 0x19AE01.. is int3 padding).

Merge items
- New data (defined in the driver only, no src/other TU defines them): float g_debugQuadAlpha 0x4A1D34 (set to 0.25f by SetColour), float g_lightGlowUp 0x41A7A0 (5.0), float g_lightGlowSide 0x41A79C (10.0). The pack calls 0x41A798.. "g_parallelAngle+N": the owner of that block should define these (initialised .data) before the final link.
- harness/vehicle/vehicle_009.drv.cpp still has its own CModelLight::SetColour stand-in (unchanged; fine while world_004 is not linked there).
- ExtractRotationBytes: declaration moved/defined in src/net/C_vt_003AC6E8.cpp; driver gained `float g_netAngleToByte; // 0x5A3900` (value 255/2pi at runtime; xbedata of the image shows 0.0 at that address, so it is set by an initialiser: owner should check).

symbols.csv rows
0x0019AAC0,CModelLight::SetColour,function,thiscall,medium,p437_mix,debug-draw glow quad of a model light; this->pose (pos,dir); ret 8
0x00102CA0,ExtractRotationBytes,function,eax matrix + 3 stack byte ptrs caller-pop,medium,p437_mix,inverse of BuildRotationBytes (0x102FD0)
0x004A1D34,g_debugQuadAlpha,data,,low,p437_mix,float 0.25 written by SetColour before the quad
0x0041A7A0,g_lightGlowUp,data,,low,p437_mix,float 5.0 (model light glow up scale)
0x0041A79C,g_lightGlowSide,data,,low,p437_mix,float 10.0 (model light glow side scale)
0x005A3900,g_netAngleToByte,data,,low,p437_mix,float angle->byte scale used by ExtractRotationBytes

Context pack gaps
- harness.py --only does not filter the --show output; the diff block of a function is printed BEFORE its header line in tryfn/harness output (easy to misread). A one-function diff view in tryfn would save calls.
- The pack did not list that 0x19AAC0 is CModelLight::SetColour (declared in include/vehicle/vehiclemodelset.h with a stand-in in vehicle_009.drv.cpp) or that app_002.drv.cpp already holds the callee stand-ins for BeginDebugDraw/BindShadowTexture/ResetAlphaBlend/RwXbDrawWithState (found by grep).
- The pack disassembly of 0x19AAC0 labelled .data floats 0x41A79C/0x41A7A0 as g_parallelAngle+N; they are scale variables, not literals.
