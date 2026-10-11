p531_rend report (RenderBloom 0x3E520)

TU count (python tools/progress.py water): before 7/19 matched, after 7/20 (RenderBloom added, NONMATCHING). No previously matching function regressed (graphicsmgr and entitymgr TUs rebuilt OK).

va | size | status | attempts | note
0x0003E520 | 0x14F6 (harness window 0x1000) | NONMATCHING | 8 | real source in src/render/water.cpp, stdcall (gm, const float *view, unsigned char noTrail) ret 0xC; the four scissor float->int conversions differ (game: x87 product spilled to a float slot + cvttss2si [slot], x1/y1 also kept in a second int slot for fiadd; ours: _ftol2). Everything before/after is structurally the same (3 passes, unrolled inline SetVertexData2f, RwXb state caches, c block 0x20 / rect 0x30 / array 0x40).

Files changed
- src/render/water.cpp: RenderBloom + helpers BloomVert4, BloomVert3, BloomRect (after CompositeView, before InitCubeProbe)
- src/render/graphicsmgr.cpp: removed the B3_MVP draft Mvp_RenderWaterView_3E520 (and Mvp_Tri3, Mvp_ScaledScissor); file now ends right after the last function
- src/debug/entitymgr.cpp: removed the Prep_3E520 and Mvp_RenderWaterView_3E520 declarations; the 3 call sites (lines ~1505, 2399, 2513) now call RenderBloom (render/water.h already included there)
- include/render/graphicsmgr.h: split _pad484/_pad8F0 area: added m_bloomVS_A 0x48C, m_bloomVS_B 0x490, m_compositeVS 0x494, m_bloomBrightPS 0x498, m_bloomBlurVPS 0x49C, m_bloomBlurHPS 0x4A0, m_compositePS 0x4A4, m_viewport[4] 0x600; offset checks CheckOff_gm_bloomPS / CheckOff_gm_viewport, sizeof check (0x9BC) still holds
- include/render/water.h: added declaration of RenderBloom
- harness/render/water.bloom.cpp (new): stand-ins D3DDevice_SetTexture (0x34DCA0, PIN_FUNC) and D3DDevice_SetRenderTargetFast (0x34CEF0, surface on stack, flags in EBX)
- harness/render/water.drv.cpp: g_bloomView, g_bloomFlag, call RenderBloom at the end of HarnessEntry

New matching rules / findings
- Harness window: ctxpack and harness stop the extent at 0x3F520 (0x1000 bytes) but the function runs to 0x3FA16 (0x14F6 per the batch): the last ~1.2 KB (pass-3 trail states, final SetRenderTarget, epilogue) cannot be compared; the diff shows our side longer than the game window. A MATCH will need the extent fixed (split/extent correction below).
- The game reads the view rectangle from g_graphicsManager+0x600..0x60C by absolute address (not through the gm parameter that the rest of the function uses): write `BloomRect(&g_graphicsManager, ...)`.
- Unsigned DWORD * float -> int in this function: `fild; test; jge; fadd 2^32; fmul; fstp [t]; cvttss2si eax,[t]`. Not reproduced: float locals, volatile float temp, (int)(float), _mm_cvttss_si32(_mm_load_ss(&volatile)) and an inline float->int helper all give _ftol2 (or movss+cvttss2si reg,xmm). The 0x4B alpha conversion `(int)(view[2]*244.0f)` does give plain _ftol2 in the game, so the rect path is special (likely a different source form, e.g. a float-returning helper).
- Constants in the pool are not the round values: 0.4 is 0x3ECCCC47 (0.399996f), 0.42 is 0x3ED70A3E (0.42000002f).

Split corrections
- 0x3E520: config extent 0x1000 vs real 0x14F6 (ends 0x3FA16); FeViewPassA 0x41480 note in water.cpp header is the existing similar case.

Merge items (header owners)
- include/render/graphicsmgr.h: added fields listed above (no existing field moved); include/render/water.h: added RenderBloom declaration. Other users that cast gm+0x494/0x4A4/0x600 (CompositeView in water.cpp still uses self+0x494 casts) can switch to m_compositeVS/m_compositePS.

symbols.csv rows
(0x0003E520 RenderBloom already present; no new addresses.) Proposed signature note: 0x0003E520,RenderBloom,func,stdcall ret 12 (gm, view, noTrail byte),high,p531_rend,"src/render/water.cpp; was MVP draft Mvp_RenderWaterView_3E520"

Context pack issues
- Pack said size 0x1000 and "no ret (noreturn?)": the function is a normal stdcall ret 0xC; convprobe misses the ret because the extent is truncated.
- Pack listed the callee D3DDevice_SetRenderTargetFast ret 0x4 + ebx, and SetTexture as "no stand-in"; no mention that tools/tryfn prints the diff of each function BEFORE its header line.
- Pack did not say an MVP draft (graphicsmgr.cpp) and entitymgr Prep_3E520 existed; found by grep of 3E520.
