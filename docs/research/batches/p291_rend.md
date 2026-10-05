p291_rend report

va | size | status | attempts | note
0x00040F90 | 0x2d6 | MATCH | 1 | SetBlurPassStates (name mine), src/render/water.cpp. Nine RwXbSetRenderState (3B=0,3C=0,40=0,8F=0,93=0,4A=0x8006,3E=1,3F=0,41=1), eight RwXbSetStageState(stage,type,3) stage-major, SetVertexShader(0x444), SetPixelShader(g_graphicsManager.m_screenBlurPS). Declared in include/render/water.h; call added to harness/render/water.drv.cpp.
0x00043570 | 0x2d5 | MATCH | 5 | ShadowDrawSegments, src/render/shadow.cpp (see rules)
0x00044170 | 0x2f2 | NONMATCHING (body written, under #if 0) | 5 | DrawSparkList. Real d3d8ltcg.lib inlines BeginPush where the game calls 0x351C20 out of line; the whole frame then differs (0x84 vs 0x98) so the body is unverified. Disabled with #if 0 because enabling it makes the driver's DrawSparkList stand-in a duplicate and DrawSparks 0x44860 regresses (needs the stand-in's EBX convention). Tried: PIN_FUNC/address-taken BeginPush, /d2 -inlT30 -inlfcsw10 (BeginPush out of line but with the lib wrapper convention esi=count+1), BeginPush/EndPush stand-ins (pusher.obj still linked: duplicate COMDAT even with /FORCE:MULTIPLE), FloatToInt (core/ftoi.h) for colour bytes.
0x0003FEE0 | 0x3e0 | not-attempted | 0 | cube-face renderer (RenderCubeFaces?): inlines d3d8 internals (CommonSetPassthroughProgram, MakeRequestedSpace, CommonSetViewport, device +0xEF8/+0xEFC/+0xC60/+0x35FB50 flags), needs the real d3d8ltcg.lib which conflicts with water's d3d.standins set (same blocker as 0x40B90/0x40820); out of the tool budget. Structure: 6 faces loop (counter [esp+0x18]), SetCubeFaceView(probe,pos,face) 0x40cf0, SetTransform, BuildFrustumPlanes 0x1af280 (0.1f,200.0f), XGMatrixMultiply, 0x40310 BuildTexProjMatrix, Clear(0,0,0x83,1.0,0), three 0x1ad350 calls on g_flowRecords[2]+8, sunlight pass if g_environment+0x14c (VSConst1 reg 0x60, BeginEffectPass, DrawEffectStrip(4), (5), EndEffectPass), SpawnFlareB(&g_environment).

Matched 2 of 4 assigned (4 attempted-ish: 3 written).

New matching rules
- (p291) Two scratch pointer params both used only after a call: the compiler gave EAX to the heavily-used one with (seg2,seg1) order. Declaring the heavily-used segment FIRST and the lightly-used LAST gave `mov edi,eax` (light) / `mov esi,ecx` (heavy) as in the game: the first-declared param arrives in ECX, the second in EAX here. So the game's EAX=light param is declared second. Verify with the diff, not R3.
- (p291) A call whose result pointer the game keeps in EDX across the call (`mov edx,ecx` before, `mov eax,edx` after XGMatrixMultiply 0x1cf153) = the real xgmath XGMatrixMultiply (known to preserve EDX), not the RwMatrixMul g_fp stand-in; 0x43DF0/0x43EF0 recompute the pointer (stand-in form). Both coexist in one TU.
- (p291) Vertex stores through stack temporaries (`movss [esp+14],x; mov ecx,[esp+14]; mov [vtx],ecx` x3) = `v.pos = Vec3(x,y,z)` with a 3-float struct with a 3-arg constructor and the member assigned from the temporary.
- (p291) `D3DDevice_SetPixelShaderConstant(0, k, 1)` with k = {1,1,1,w}: w = (b*0.7f)*a written as `float w = b*0.7f; k[3] = w*a` gave the game's mulss order.
- (p291) Float->int `movss [x],xmm0; cvttss2si eax,[x]` = FloatToInt (core/ftoi.h); a plain (int) of a copy-constructed CVec4 member gave x87 _ftol2.
- (p291) Real d3d8ltcg.lib inlines BeginPush (CIL) into game code even when its address is taken or PIN_FUNC'ed; the game calls it out of line (0x351C20, push count). Unsolved; /d2:"-inlT30 -inlfcsw10" keeps it out of line but with esi=count+1.

Split corrections: none.

Merge items (headers)
- include/render/water.h: added `void SetBlurPassStates();   // 0x40F90`.
- include/score/scoreshadow.h: ShadowDrawSegments declaration kept (same types); only parameter names swapped (first = heavy segment = ECX, second = EAX) and comment changed. Callers in src/score/score_007.cpp now pass (&a, &b) instead of (&b, &a) to keep the same registers; harness/score/score_007.drv.cpp stand-in renamed/ordered accordingly (score_007 stays 0/2, unchanged).
- New type in src/render/shadow.cpp: SShadowPosVert {SShadowVec3 pos; float u,v;} g_shadowVerts[8] at 0x0054F058 (same strip as g_shadowQuad 0x54F064 seen as 20-byte {x,y,z,u,v} vertices). Datadefs: g_shadowQuad and g_shadowVerts overlap in the final link; define only one (the strip starts at 0x54F058, so g_shadowVerts is the true array, g_shadowQuad's u/v are its members +0xC/+0x10 of element i-? ). Needs to be reconciled by the data-definitions owner.
- Harnesses touched for the new externs (shadow.cpp is compiled as a callee there): harness/physics/physics_003.render.cpp (g_shadowVerts), harness/physics/physics_003.shadowdeps.cpp and harness/debug/entitymgr.standins.cpp (D3DDevice_SetPixelShaderConstant, XGMatrixMultiply stand-ins). progress: physics_003 3/3, entitymgr 18/21, shadow 10/10, water 7/14, render_020 2/4.

Proposed symbols.csv rows
0x00040F90,SetBlurPassStates,function,cdecl,high,p291_rend,render states + shaders of the FeView blur pass (called from 0x41500)
0x00043570,ShadowDrawSegments,function,custom(ecx=seg1 eax=seg2 +4 stack),high,p291_rend,quad strip between two movement segments
0x00044170,DrawSparkList,function,custom(ebx=pool),medium,p291_rend,spark push-buffer writer (body under #if 0 in render_020.cpp)
0x0054F058,g_shadowVerts,data,,medium,p291_rend,8 x 20-byte {x y z u v} blob-shadow vertices (g_shadowQuad is +0xC of it)

Context pack gaps
- ctxpack gave 0x40F90 no name and the field offsets list was not useful; the g_rsList/g_rsQueued names it printed are the RwXb queues (g_rwXbRenderState*, g_rwXbStageState*) declared in include/rw/rwcore.h with inline RwXbSetRenderState/StageState: the pack should map data addresses to those existing externs.
- 0x43570: "g_shadowQuad+0x8?" labels were wrong (the array starts 12 bytes earlier, stride 0x14 push-buffer vertices at 0x54F058).
- The pack did not say that harness/physics/physics_003.render.cpp and harness/debug/entitymgr.standins.cpp #include src/render/shadow.cpp (new externs there broke nothing only because stand-ins were added by hand).
