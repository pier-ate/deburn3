p267_rend report
va | size | status | attempts | note
0x00043350 | 0x219 | MATCH | 1 | SetupBlobShadow (placeholder name), shadow.cpp; RwXbSet*State inlines + quad strip uv floats at 0x54F064 (8 x 20-byte verts)
0x00043920 | 0x259 | MATCH | 2 | BeginDebugDraw, shadow.cpp; g_shadowFlag store must come AFTER RwXbSetRenderState(0x9D, bits of local float 1.0f)
0x000310F0 | 0x235 | NONMATCHING | 6 | FixupLoadedModel (now bool, returns true); one swap: game stores blob[0].data before loading blob[1].flags; SBlurSet::Relocate expanded via static __forceinline helper (RelocateSetInline)
0x00032580 | 0x284 | NONMATCHING | 7 | DrawEffectStrip; one swap at entry: game's xorps xmm0 precedes load of g_sunTexA, ours loads it first. Everything else identical (frame 0xa8, mode in EBX)

New matching rules
- A rep movsd 64-byte copy before the first call + `and esp,-16`/EBX param = `XGMATRIX world = *(XGMATRIX*)m; ... XGMatrixMultiply(m, &world, view)` (the copy keeps the piecewise-built local; it also frees ESI/EDI so the mode param arrives in EBX).
- Inline set Relocate inside a caller needs a static __forceinline expansion (plain member call stays out of line even in the same TU).
- Storing a dword through a pair struct vs separate fields did not change the load-hoisting past the store (0x310F0).
- RW stage-texture slot [0] (0x75DB70) is both g_rwXbStageTexture[0] (rw.standins) and g_rwBoundTexture (shadow.cpp) and g_2dBoundTexture.

Split corrections: none.

Merge items (headers): none changed. Edited existing declarations: FixupLoadedModel now `bool FixupLoadedModel(void *buffer)` (src/world/trafficmodels.cpp:1841 decl, harness/world/trafficmodels.btv.cpp stand-in updated).
New externs added in src (placeholder names): shadow.cpp g_shadowQuad (0x54F064), g_debugVertexShader (0x460764); render_004.cpp g_effectVB (0x4A1CF8), g_effectDrawArg (0x4A1CFC).
Harness changes: new harness/render/shadow.texdict.cpp, shadow.stricmp.nogl.cpp, radialblur.model.cpp, render_004.shaderconst.cpp; physics_003.render.cpp / physics_003.shadowdeps.cpp (BeginDebugDraw stand-in removed since the real one is now in shadow.cpp; defs for g_shadowQuad, g_debugVertexShader, g_hudTextures, Find, g_graphicsManager added); render_004.drv.cpp now links xgraphicsltcg.lib (d3d.standins kept; real d3d8ltcg conflicts with it).
Other TUs with their own BeginDebugDraw stand-ins (app_002, vehicle_006 drivers) unaffected.
Progress after: shadow 9/9, radialblur 14/23 (unchanged), render_004 3/4, physics_003 3/3, entitymgr 18/21.

symbols.csv rows
0x00043350,SetupBlobShadow,func,cdecl,likely,p267_rend,blobbyshadow texture + render/stage states + quad uv strip
0x00043920,BeginDebugDraw,func,cdecl,likely,p267_rend,debug-draw render/stage states
0x000310F0,FixupLoadedModel,func,esi=buffer,likely,p267_rend,relocates loaded model block; returns true
0x00032580,DrawEffectStrip,func,ebx=mode,likely,p267_rend,effect quad strip draw (modes 1/4/6)
0x0054F064,g_shadowQuad,data,,likely,p267_rend,8 x 20-byte verts uv strip
0x00460764,g_debugVertexShader,data,,guess,p267_rend,vertex shader handle for BeginDebugDraw
0x004A1CF8,g_effectVB,data,,likely,p267_rend,quad vertex buffer SetStreamSource(0,vb,0x20)
0x004A1CFC,g_effectDrawArg,data,,guess,p267_rend,third arg to LightDraw(5,0x540,x)

Pack gaps: first 175 lines of ctxpack (RULES copy) fine; no dumps for g_sunTexA/B/C as ints (environment.cpp declares them); 0x34E9A0 call roles (EAX=count, ECX=register, stack=data) not stated; pack lacked note that d3d.standins conflicts with real lib linking; function sizes for 0x310F0 show a push ecx counter spill (matches as written).
