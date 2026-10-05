Batch p279_rend report
(Note: I ran one read-only `git diff --stat` by mistake; no other git use.)

va        | size  | status          | attempts | note
0x00040CF0| 0x27c | NONMATCHING     | 6 | SetCubeFaceView (src/render/water.cpp). Structure, ret 8, EAX=face, stack probe/pos right. Differs: probe stays ESI/face EDI (game probe=EBX, face=ESI, EDI for rep movsd); our 0/1 constants hoisted to xmm3/xmm4 (game reloads xorps/movss per case path); case vectors are scheduled differently. Cases decoded: face0..5 = (look,up,right) rows (row2,row1,row0): +X (1,0,0)(0,1,0)(0,0,-1); -X (-1,0,0)(0,1,0)(0,0,1); +Y (0,1,0)(0,0,-1)(1,0,0); -Y (0,-1,0)(0,0,1)(1,0,0); +Z (0,0,1)(0,1,0)(1,0,0); -Z (0,0,-1)(0,1,0)(-1,0,0).
0x00040820| 0x2b6 | NONMATCHING (not checkable) | 4 | LoadWaterTextures. Written from disasm+Ghidra; Find("WaterFresnel"), 17x Graphics/%d.bum, CreateTexture2(128,128,1,3,0,V8U8), per-level GetLevelDesc/LockRect/Read/swizzle/Close. The swizzle block (XGBytesPerPixelFromFormat, malloc, memcpy, XGSwizzleRect, free) is #if 0 because with it the harness link crashes (LNK1000 on CIL xgraphicsltcg objects, even with stand-ins). Inlined d3d8ltcg code needs the real lib, which conflicts with water.d3d.cpp (same as 0x40B90).
0x0002EF90| 0x2c4 | NONMATCHING     | 8 | InitBlurEffects (src/render/radialblur.cpp). Frame, ret 4, EBP=gm, ebx=0, all stores, three inlined font blocks (relocate loop + FontEqualiseDigits(edi)) match structurally. Only scheduling: game loads font-table dict/font pointers early (esi/edx/ecx between the first stores, eax=[3E7BA4] after the -1 stores); ours loads them right before the font stores.
0x0004A470| 0x2cf | not-attempted   | 0 | out of tool budget (aligned 0x124 frame, 8-segment quad grid, calls 0x1c7960 Draw2DColouredVerts with EAX=out, caller 0x4AE40 DrawBoostFlames).
Counts: matched 0 / attempted 3 / assigned 4.

New rules
- tryfn prints each function's diff BEFORE its label line ("0x... name: differs" follows its diff).
- tryfn/harness --only is ignored for the printing order; extract the block above the label line.
- A static function with stack params that LTCG would move to registers: CONV_STACK(p) on each; plain `__stdcall` free function gets EAX for the first scalar (face) when the others are pinned.
- A harness stand-in that DEFINES a CRT/XG function (free, malloc, XGSwizzleRect...) while xgraphicsltcg.lib (CIL) is linked can crash link.exe (LNK1000, /FORCE:UNRESOLVED): water TU.
- CVec2 member in a cast view struct is 8-aligned: it shifts following offsets by 4 (use a plain {float x,y;}).

Split corrections
- 0x40CF0: real extent 0x40CF0-0x40F6C (0x27c) plus its jump table 0x40F6C-0x40F84 (6 dwords); config says 0x294.
- 0x40820: ends 0x40AD6 (0x2b6) as listed; ctxpack said 0x2b3 in Ghidra.

Merge items (headers, additions only)
- include/render/water.h: added `void __stdcall SetCubeFaceView(SCubeProbe *probe, const CVec4 *pos, int face);` (0x40CF0) and `bool __stdcall LoadWaterTextures(CTexture **out);` (0x40820, + `struct CTexture;`, `struct CVec4;` forward decls).
- include/render/radialblur.h: added `void __stdcall InitBlurEffects(CGraphicsManager *gm);` (0x2EF90).
- New harness files: harness/render/water.load.cpp (stand-ins for 0x40820), harness/render/radialblur.init.cpp (globals + Init2DState stand-in; includes src/cg1/render2d/render2d_005.cpp for the real FontEqualiseDigits). harness/render/radialblur.drv.cpp and water.drv.cpp got one call each.
- src/render/radialblur.cpp now declares externs: g_fontSlots (0x3E7B98, stride 0xC {font,dict,flags}), g_globalFontName (0x3C84C8), g_headFontName (0x3C84CC), g_blurVSDecl (0x387CD4), g_blurVSProgram (0x3EAD60), g_blurEffectsOn (0x4A1D28), g_blurTune (0x4D6FE0), g_modelBlurResetState (0x4D6C90, int[6]); datadefs may want to own them (g_modelBlurState overlaps vehiclemodel's CModelBlurState).

Proposed symbols.csv rows
0x00040CF0,SetCubeFaceView,function,stdcall-ltcg,likely,p279_rend,face in EAX; probe and pos pushed; ret 8
0x00040820,LoadWaterTextures,function,stdcall,likely,p279_rend,loads WaterFresnel + 17 Graphics/%d.bum bump maps; ret 4
0x0002EF90,InitBlurEffects,function,stdcall,likely,p279_rend,CGraphicsManager blur/font setup; ret 4
0x003E7B98,g_fontSlots,data,,likely,p279_rend,3 x {CFont*; CTexDict*; flags} stride 0xC
0x003C84C8,g_globalFontName,data,,likely,p279_rend,char* "GlobalFont"
0x003C84CC,g_headFontName,data,,likely,p279_rend,char* "HeadFont"
0x004A1D28,g_blurEffectsOn,data,,guess,p279_rend,byte set to 1 by InitBlurEffects
0x004D6FE0,g_blurTune,data,,guess,p279_rend,8 floats + byte at +0x25 (0x4D7005)

ctxpack gaps
- Ctxpack lacked CFont layout (two conflicting CFont structs in hudwidget.h and eatrax.h); had to read eatrax.h.
- Globals 0x3E7B98.. (font table) and 0x3C84C8/CC were "no decl"; pointer-table meaning had to be derived by dumping data.
- 0x40CF0 jump table (0x40F6C) not mentioned beyond hint; case decode done by hand.
