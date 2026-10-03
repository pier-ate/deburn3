Batch p2_dbg report (src/debug/entitymgr.cpp). progress.py entitymgr: 15/18 matched (was 9/12; the 3 non-matching are the pre-existing NONMATCHING BeginFrame, RenderStream, SEntityLayout ctor, unchanged).

va | size | status | attempts | note
0x001AD050 | 0xc1 | MATCH | 2 | CMeshRenderer::RenderGroup; real body now in src (old harness stand-in removed); CBoxCorners::Build stand-in needs PIN_METHOD (this=ECX)
0x001AD510 | 0xc3 | MATCH | 1 | DrawLightChainA (stdcall ws,a,b,all)
0x001AD5E0 | 0xc6 | MATCH | 1 | DrawLightChainB; calls sibling SetTypeB (0x3A3C0)
0x001ACD20 | 0xd1 | MATCH | 1 | EntityMgr_DrawDebugBuffer (mgr=EAX); real shadow.cpp via physics_003.render.cpp
0x001AABD0 | 0xda | MATCH | 2 | EntityMgr_ResetEffects (mgr=ESI); needed g_effectTarget/Saved escaped in driver
0x001AD6B0 | 0xe7 | MATCH | 5 | WorldStream_CullBlocks (self=EAX)

New rules
- Two arrays zeroed in a counted loop (`a[i]=0; b[i]=0;` x6) compile to the interleaved fully unrolled stores.
- 8 corner vectors: `CVec4 c0,c1; c0 = Field<CVec4>(..)` (assignment) gives movaps; copy-construct gives 4 integer moves. Declare then assign.
- Pointer-walk loop `for (n=17; n; n--, blocks++, flags++)` reproduces the two-pointer + dec/jne form (indexed loop put `this` in EBX); increment-expression order sets the add order.
- `x = (x & 0xFFFC) | r` with r computed into an int local first gives `or ecx,eax`; inline `(.. ) | Call()` gives `or eax,ecx`.
- A callee called with a `push ebx` that is also the register save (RenderGroup -> CBoxCorners::Build) is just a stack arg; the callee (ebx=group) is not restored (custom conv).
- Escape globals that the original reloads after stores to the object (g_effectTarget): else the load is hoisted to function top.
- Inlined RW state cache setters (RwXbSetRenderState, states 0x93 and 0x40) need harness/render/rw.standins.cpp globals; harness/physics/physics_003.render.cpp can be included whole for BeginDebugDraw/SetDebugTexture + real shadow.cpp.

Split corrections: none. (0x1AD4A0 WorldSectionAt was already matched; 0x1AD7A0 and 0x1ADA40 callers are not yet decompiled.)

Merge items (additions only)
- include/render/lightvolume.h: added `void SetTypeB(int *type);  // 0x3A3C0 (this=EAX, type=ESI)` to CLightVolume.
- include/debug/entitymgr.h: added decls DrawLightChainA/B (0x1AD510/0x1AD5E0), EntityMgr_DrawDebugBuffer (0x1ACD20), EntityMgr_ResetEffects (0x1AABD0), WorldStream_CullBlocks (0x1AD6B0).
- src/debug/entitymgr.cpp declares locally (not in headers): FrustumTest (0x1B23F0, cdecl), LightDraw (0x1D7D10, cdecl), SetVSConstant4, SetBlendMode, g_effectSavedTarget (0x4A1D08), g_unk4A1D2B, g_unk3F9D24, g_cullTotals[2][6] (0x479530). g_lightVolume (0x549E50) is extern there; render_009 harness defines it.
- Harness: removed the RenderGroup stand-in from harness/debug/entitymgr.standins.cpp; added stand-ins + includes of ../render/d3d.standins.cpp and ../physics/physics_003.render.cpp there.

symbols.csv rows
0x001AD050,CMeshRenderer::RenderGroup,func,"this=stack group=ebx ret4",likely,p2_dbg,"entitymgr; draws lit parts of a mesh group"
0x001AD510,DrawLightChainA,func,"stdcall ws,a,b,all ret0x10",likely,p2_dbg,"entitymgr; walks lighting record chain (+0x12D links), SetType"
0x001AD5E0,DrawLightChainB,func,"stdcall ws,a,b,all ret0x10",likely,p2_dbg,"entitymgr; same on m_near[1] (+0x180 links), SetTypeB"
0x001ACD20,EntityMgr_DrawDebugBuffer,func,"mgr=eax",likely,p2_dbg,"entitymgr; draws buffered debug tris (+0x1500, count +0x24C4)"
0x001AABD0,EntityMgr_ResetEffects,func,"mgr=esi",likely,p2_dbg,"entitymgr; zero counters, release effect targets"
0x001AD6B0,WorldStream_CullBlocks,func,"self=eax",likely,p2_dbg,"entitymgr; per-block frustum bits into ushort[17] at +0x58"
0x001B23F0,FrustumTest,func,"cdecl frustum,corners8",likely,p2_dbg,"math_001; g_graphicsManager+0x680 vs 8 corners; returns 0..3"
0x001D7D10,LightDraw,func,"cdecl 3 ints",likely,p2_dbg,"RW; light volume draw"
0x0003A3C0,CLightVolume::SetTypeB,func,"this=eax type=esi",likely,p2_dbg,"render_009 sibling of SetType"

Pack gaps: 0x1B23F0 (and 0x1D7D10) callee had no decl/name; the pack could say that the box arg in RenderGroup is the `push ebx` save/arg overlap; no stand-in suggestion for RwXb inline state setters (found rw.standins.cpp by grep).
