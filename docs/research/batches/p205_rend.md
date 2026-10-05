p205_rend report

va         | size  | status                          | attempts | note
0x0003D890 | 0x150 | NONMATCHING (near: regs only)   | 6        | CreateBlurTargets(CGraphicsManager*) __stdcall. Real d3d8ltcg.lib (HARNESS-LINK + /d2:-inlT60, found with inlsweep: T<=60 keeps CreateSurfaceOfTexture out of line). 25 diff lines: game keeps this in EBX, size-table ptr in EBP, store ptr = this+0x86C in EBX; mine swaps EBX/EBP.
0x00040B90 | 0x15b | NONMATCHING (not checkable in TU)| 3      | InitCubeProbe(SCubeProbe*) __stdcall. In a scratch harness with the real lib (build/agent_p205_rend/water.drv.cpp, + pin of D3DDevice_CreateSurface2) the calls/arguments match; left: register homes (probe EDI vs EBP, counter EBX vs ESI, slot ptr EBP vs EBX) and our frame is 4 bytes bigger (locked.pBits store dropped since our CIL FindSurface can't escape it). TU harness has only opaque stand-ins (harness/render/water.cube.cpp), so it reports "differs".
0x00031690 | 0x163 | MATCH                           | 1        | SetupModelBlur(SModelBlurLights*) this=EDI. Inlined RwXbSetRenderState/StageState + CVec4 copy + SetVertexShaderConstant1.
0x00031920 | 0x18e | NONMATCHING (transposes only)   | 4        | SetBlurConstants(const CMatrix*) view=EAX. Everything but the two TransposeStore expansions matches (see annotation). Same unsolved transpose as 0x40500.

Counts: 1 MATCH / 4 attempted / 4 assigned. radialblur 11 -> 12/19, graphicsmgr 3/4, water 4/8 (no regressions; progress.py run per TU).

New matching rules
- A function that inlines d3d8ltcg.lib bodies (CreateTexture2, GetSurfaceLevel2, GetCubeMapSurface2, LockRect) is checkable only against the real lib: HARNESS-LINK d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED, and the TU's d3d.standins.cpp must not be linked (duplicate definitions). graphicsmgr.d3d.cpp is now commented out for that reason (graphicsmgr's other 3 functions still MATCH with the real lib).
- Lib CIL functions inlined differently from the game when the whole program has few callers: sweep the LTCG inline budget with `python tools/inlsweep.py 0x<va>` (graphicsmgr: T<=60 out-lines CreateSurfaceOfTexture like the game). A lib function the game calls with stack args (D3DDevice_CreateSurface2 0x34FAF0) needs an address pin (`void *volatile p = (void*)&D3DDevice_CreateSurface2;`) or LTCG gives it a custom convention.
- Game cube-map face clear: `locked.pBits = (void*)((DWORD)locked.pBits | 0xF0000000)` (uncached alias) then memset 0x8000; the or and the store-back are visible in the original.
- 0x1CF351 = XGMatrixPerspectiveFovLH(pOut=ECX, fov, aspect, zn, zf pushed, ret 0x10); 0x1CF153 = XGMatrixMultiply(pOut, a, b) ret 0xC (already used in water ReflectView).
- Render-state ids from the inlined queue: 0x3B,0x3C,0x40 (value table 0x75D4A0+4*id, dirty 0x75DB80+4*id); stage-state (stage 1, type 0/1) value 0x75D744/0x75D754.
- TransposeStore helper: write volatile `dst` before `src` (spill slots then match the game's [esp+8]=src, [esp+0xc]=dst order); the SSE schedule still differs.

Split corrections: none.

Merge items (header owners)
- include/render/graphicsmgr.h: ADDED `struct D3DTexture;` fwd decl; replaced `_pad868[0x87C-0x868]` by `_pad868[4]`, `D3DTexture *m_blurTextures[4]` (+0x86C), unchanged `m_renderTargets[4]` (+0x87C), new `int m_renderTargetCount` (+0x88C), `char m_blurSurfaces[4][0x18]` (+0x890), plus CheckSize 0x8F0. sizeof grew from 0x88C to 0x8F0 (nothing outside +0x868..+0x88C moved).
- include/render/water.h: ADDED struct SCubeProbe + `void __stdcall InitCubeProbe(SCubeProbe*)` (0x40B90).
- include/render/radialblur.h: ADDED `struct SModelBlurLights; void SetupModelBlur(SModelBlurLights*)` and `void SetBlurConstants(const CMatrix*)` (0x31920); src/render/radialblur.cpp no longer has the extern for SetBlurConstants (now defined there); g_blurStageTex (0x4D6C00) is a new extern in that file.
- Harness edits: graphicsmgr.drv.cpp (HARNESS-LINK lines, CreateBlurTargets call, g_blurTextureSizes defined with {256,128,64,32} = .rdata 0x3876C4), graphicsmgr.d3d.cpp (include commented out), water.drv.cpp (InitCubeProbe call), new harness/render/water.cube.cpp (opaque stand-ins), radialblur.drv.cpp (SetBlurConstants stand-in removed, g_blurStageTex + ModelBlur helper added).
- Whole-program note: g_blurTextureSizes (0x3876C4, 4 ints) is `extern const int[4]` in src/render/graphicsmgr.cpp: the data TU must define it (.rdata); 0x3876D4 holds a float constant right after.

Proposed config/symbols.csv rows
0x0003D890,CreateBlurTargets,function,stdcall,medium,p205_rend,graphicsmgr; creates 640x480 tiled + 3 linear surfaces and four R5G6B5 blur textures (256..32) with level-0 surfaces; ret 4 gm
0x00040B90,InitCubeProbe,function,stdcall,medium,p205_rend,water; 128x128 cube texture + depth surface + six face surfaces cleared via 0xF0000000 alias; probe at gm+0x9D0; ret 4
0x00031690,SetupModelBlur,function,custom(edi=this),medium,p205_rend,radialblur; render/stage states + colour constant 0x6C + copies gm+0x38..0x44 to +0x338 of g_modelBlurState
0x00031920,SetBlurConstants,function,custom(eax=view),medium,p205_rend,radialblur; view*gm+0x580 transposed to vs constants 0x70/0x74
0x003876C4,g_blurTextureSizes,data,,medium,p205_rend,{256,128,64,32} .rdata
0x004D6C00,g_blurStageTex,data,,low,p205_rend,copied to g_rwXbStageTexture[1] by 0x31690
0x001CF351,XGMatrixPerspectiveFovLH_reg,function,custom(ecx=out),medium,p205_rend,pOut in ECX, 4 floats pushed, ret 0x10
0x001CF153,XGMatrixMultiply,function,stdcall,medium,p205_rend,pOut,a,b ret 0xC

Context pack issues
- ctxpack listed graphicsmgr/water callees as plain non-LTCG D3D internals; the real picture is inlined d3d8ltcg CIL (CreateTexture2/GetSurfaceLevel2/GetCubeMapSurface2/LockRect): a "this TU needs the real lib instead of d3d.standins" hint would have saved calls.
- 0x1CF351/0x1CF153 shown as "?" with no name (they are XGMatrixPerspectiveFovLH / XGMatrixMultiply).
- Pack gave no struct for 0x31690's `this` (g_modelBlurState, CModelBlurState defined only inside vehiclemodel.cpp).
- inlsweep.py ignores a missing HARNESS-LINK in the TU and just reports "build failed" if stand-ins conflict with the real lib.
