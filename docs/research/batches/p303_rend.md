Batch p303_rend report

va | size | status | attempts | note
0x00032930 | 0x30a | NONMATCHING | 8 | affine matrix inverse (MatrixInverse(CMatrix*), this=EAX): structure matches; game loads b.z,c.y,c.z,b.y into regs after the row copies and puts a/b/c at esp+0x10/0x20/0x30, ours reloads from memory with other slots
0x00035740 | 0x32a | NONMATCHING | 8 | CStreak::Init(int type) (this=ESI, type=EAX); field sequence, switch and jump table match; colour byte loads are batched in the game (loads before stores), zero/one/dir store order and f44 movss copy differ
0x0002F650 | 0x984 | not-attempted | 0 | loading-screen draw (stdcall float progress, ret 4); too large for the batch budget; see notes
0x00031AB0 | 0x35c | NONMATCHING | 8 | DrawPart(gm, part, arg) __stdcall; ~100 diff lines of shape: stack slots of the CVec4 locals (F/G swapped), mask copy, constant hoisting

New matching rules / observations
- 0x31AB0: the inlined stage/render-state setters are rw/rwcore.h's RwXbSetStageState / RwXbSetRenderState; the out-of-line 0x313A0 (BlurSlotSet) is RwXbSetStageState(slot, id, value) and 0x15750 is RwXbSetRenderStateOOL (a game's DrawPart uses both inline and out-of-line copies in different arms).
- 0x31AB0: shader handles read as absolute addresses ([0x4d6558]) = g_graphicsManager.field, not gm->field (gm param then keeps ESI).
- 0x31AB0: `(1.0f/d)*0.25f*b` is reassociated to b first; two statements (`q = (1/d)*0.25f; w = q*b`) keep the game's order.
- 0x31AB0 / 0x34E9A0 SetPixelShaderConstant: in the radialblur harness the real d3d8ltcg.lib copy stays stdcall; an LTCG stand-in (new harness/render/radialblur.psconst.cpp, copy of render_004.shaderconst.cpp's) gives the game's EAX=count/ECX=reg convention.
- 0x32930: operator-() (inline asm xor with 0x80000000 through a stack slot), CVec4::operator*=(float) via `lea esi,[tmp]` and Abs()/IsNearZero (fld/fabs/fstp) are all in the game's body: it is a cofactor/adjugate inverse using the header helpers.
- 0x35740: a CStreakDef table at 0x4182A0 (stride 0x80) precedes g_trailDefs (0x418EA0); CStreak::Init copies fields from it.

Split corrections
- config/function_starts_vtable_agent.csv: 0x2F9A0 is NOT a function start (inside 0x2F650, which really spans 0x2F650-0x2FFD4, ret 4 at 0x2FFD1).
- 0x35740 size: batch said 0x33c, real end is 0x35A6A (0x32a bytes); 0x35A6C-0x35A7B is its 4-entry jump table.

Merge items (include/ additions)
- include/render/flare.h: added `struct CMatrix; void MatrixInverse(CMatrix *m);` (0x32930).
- include/render/trails.h: added struct CStreakDef (0x80 bytes, size-checked), `extern CStreakDef g_streakDefs[]; // 0x004182A0`, and `void Init(int type);` member in CStreak (0x35740).
- Harness: render_006.drv.cpp (MatrixInverse call + core/matrix.h include), render_007.drv.cpp (g_streakDefs, g_streakObjs, Init loop), radialblur.drv.cpp (DrawPart stand-in removed: it is now the real src function; LightDraw, RwXbSetRenderStateOOL stand-ins, g_2dBoundTexture, g_environment), new harness/render/radialblur.psconst.cpp.
- src/render/radialblur.cpp: DrawPart now defined (was extern); includes cg1/twod.h and world/environment.h; struct SBlurTuneTab added (SBlurTune already existed for another use). Other harnesses that #include src/render/radialblur.cpp: none found (not grepped beyond harness/render).
- 0x31AB0: `arg` kept void* (DrawBlurParts passes it); used as byte mask.

symbols.csv rows (addresses not checked against the file by tool; verify before merging)
0x00032930,MatrixInverse,function,custom(this=EAX),medium,p303_rend,in-place affine inverse of CMatrix (cofactors/det, row3=-(t*R^-1))
0x00035740,CStreak::Init,function,custom(this=ESI;type=EAX),medium,p303_rend,fills a streak from g_streakDefs[type]; allocs two segment rings via g_onlineAlloc
0x004182A0,g_streakDefs,data,-,medium,p303_rend,CStreakDef[24] stride 0x80 (precedes g_trailDefs 0x418EA0)
0x00031AB0,DrawPart,function,stdcall(ret 0xC),medium,p303_rend,draws one blur part: stage/RS setup by pass mask then LightDraw(6,f10,off_c)
0x0002F650,DrawLoadingScreen,function,stdcall(ret 4),low,p303_rend,float progress; statics guarded by bits in 0x754C30; Clear, RenderWater(0), HUD text "LOADING" and bars

0x2F650 notes (for the next attempt): arg float progress (stack, ret 4); if (progress > 0) g_loadProgress(0x75479C)=progress; if (g_race.input flag 0x4D4002 && !g_fe_5A3749) g_input.Poll() (edi); D3DDevice_Clear(0,0,0xF3,0,1.0f,0); g_feClearedFlag=1; g_graphicsManager.RenderWater(0) (esi,edi); HudBeginBatch; then HudFontTextWidth/DrawFontString("LOADING") with colour (0.36,0.6,0.75,1)*one, Draw2DFlatRects / DrawFeColouredQuad calls for bars (consts 320/160/210/260/310/240, 0.9, 0.1, 435/420/423.75), Flush2D if g_2dBatchCount, HudEndBatch, FeReleaseHandle(g_currentView+0x58), g_currentView=g_currentView2=0, if (g_loadProgress < 0.75) g_loadProgress += 0.01. Statics: CVec2 pairs at 0x754C28 (1,0.9), 0x754C20 (320,160), 0x754C18 (320,210), 0x754C10 (320,260), 0x754C08 (320,310), float 0x754C00 (240) initialised via guard bits 0..5 of 0x754C30.

Context-pack issues
- ctxpack listed "0x32930 caller 0x33130 realign16": fine; no call-site args for 0x32930 beyond EAX.
- ctxpack gave no layout for CStreak/g_streakDefs (0x4182A0) at 0x35740 and called the first-use "esi" `this` without a type; I had to infer CStreak::Init from the caller 0x17E9B2 and the existing CStreak header.
- ctxpack for 0x31AB0 lists RwXbSetRenderStateOOL/BlurSlotSet as plain callees but not that they are the out-of-line copies of rwcore.h inlines; a hint when callee bodies equal a header inline would help.
- Extent of 0x35740 reported 0x33c in the batch header (real 0x32a); 0x2F650 extent warning was correct.
