p230_rend report

va        | size  | status        | attempts | note
0x00049E40 | 0x181 | NONMATCHING   | 8 | DrawBoostSprite(const CHudSprite *spr /*ESI*/, unsigned char shade /*AL*/, float alpha /*stack*/). Convention, constants, Set2DTexture inline and Draw2DRects call match; only frame layout (game: colour vector at [esp+0x30], corners at [esp+0x20]; ours swaps them) and constant hoist order (xmm4-6) differ. Permuter candidate.
0x0002ECC0 | 0x1a8 | NONMATCHING   | 7 | CreateEffectTargets(CGraphicsManager *gm), __stdcall. Convention + Create stand-in match; 4 diff lines: game does `lea eax,[ebp+0x48]` after the tan multiply and stores x through EAX; stores 30.0 at +0x6C before loading the camera for the SetNearClip.
0x00031E70 | 0x1ac | MATCH         | 5 | DrawBlurPartsSkinned (view EAX, count ECX, 7 stack params, ret 0x1c). Uses XGMatrixTranspose (inlined from xgraphicsltcg.lib) and D3DDevice_SetVertexShaderConstant (inlined from d3d8ltcg.lib).
0x00033F20 | 0x1b6 | MATCH         | 4 | FlushFlareB (render-state queue + shader set + RwXbDrawWithState).
BONUS 0x00031920 SetBlurConstants (existing NONMATCHING) -> MATCH by replacing the hand TransposeStore with XGMatrixTranspose (removed TransposeStore from radialblur.cpp).

Counts: matched 2 of 4 assigned (+1 bonus MATCH on 0x31920); 2 NONMATCHING.
progress.py: radialblur 12/19 -> 14/21; render_006 2/3 -> 3/4; C_vt_003AB368 9/12 -> 9/13 (no regressions).

New matching rules
- The game's 4x4 transpose that looks like "movaps rows, unpcklps/unpckhps, movlps/movhps stores" is XGMatrixTranspose inlined from xgraphicsltcg.lib (not a hand TransposeStore with volatile slots). Use `XGMatrixTranspose(&dst, &src)` with the real lib linked (HARNESS-LINK already in radialblur.drv.cpp). Matches 0x31E70 and 0x31920 exactly, incl. the [esp+0x18]/[esp+0x1c] spill slots. Likely also fixes other "same unsolved TransposeStore" cases (0x40500 water, src/render/water.cpp TransposeStore): try it.
- Index the source (`&matrices[i]`, `palette[i*3+k]`) instead of walking pointers (`m++`, `out += 3`) when an inlined lib body takes the pointer: pointer-walking spilled the pointer in memory and moved set/loop registers.
- `D3DDevice_SetVertexShaderConstant(reg-96, p, n)` (d3d8.h D3DINLINE) with n runtime reproduces the 1 / 4 / shadow-copy+NotInlineFast tri-branch, with the 0x35D6A8 dirty-flag test (`test bl,cl` using the shared 0x10 constant). Call it with Register = ConstantReg - 0x60 (0xA7 -> 0x47).
- A stdcall's register param that your build puts in EBX but the game keeps on the stack (SBlurSet *set): CONV_STACK(set) (convprobe `match` showed ebx in regs[]).
- `x*c1*c2+c3` chains of float literals: write separate statements (`t = t*0.06f; t += 0.94f;`) to stop constant folding; the game keeps all three multiplies/adds with constants hoisted to xmm4-6.
- CRenderTarget::Create stand-in giving this=ESI, width=EBX, height=EDI, depth stack: use this 3 times, height 3, width 2 after opaque calls (harness/render/radialblur.rt.cpp) plus ALIGN_NEED().
- FlushFlareB: the 4 vertices at 0x4D9198 (stride 0x18: x,y,z,colour,u,v) are one array; g_flareCorners (0x4D91A8) is a view of u,v. Accessing colour at g_flareCorners[-1] gave `ecx-4` address arithmetic; a real symbol at 0x4D9198 matched (CFlareQuadVertex g_flareQuad[4], local extern in render_006.cpp).

Split corrections
- none.

Merge items (include/ additions only)
- include/render/boostwidget.h: added `void DrawBoostSprite(const CHudSprite *spr, unsigned char shade, float alpha);   // 0x49E40`.
- include/render/radialblur.h: added `void __stdcall CreateEffectTargets(CGraphicsManager *gm);` (0x2ECC0) and `DrawBlurPartsSkinned(...)` (0x31E70).
- src-local externs to place in a header/datadefs later: g_flareQuad (0x4D9198, CFlareQuadVertex[4] overlaps g_flareVerts/g_flareCorners region: the final link must define ONE symbol at 0x4D9198 and make g_flareCorners = g_flareQuad+0x10 view); g_rsCount/g_rsList/g_rsQueuedTab/g_rsValueTab (0x75DB60/0x75DE20/0x75DB80/0x75D4A0, also declared in src/cg1/render2d/render2d_006.cpp); g_boostSpriteTex 0x4607C4, g_boostSpriteTint 0x3FCAE0, g_spriteTuneA/B/C 0x54F444/0x54F45C/0x54F3D8 (placeholder names, in C_vt_003AB368.cpp).
- harness additions: harness/render/render_006.rw.cpp (RwXbSet*Shader via rw.standins.cpp), harness/render/radialblur.rt.cpp (CRenderTarget::Create + RwCamera* stand-ins), driver edits in render_006.drv.cpp (now HARNESS-LINK d3d8ltcg), radialblur.drv.cpp, C_vt_003AB368.drv.cpp (Flush2D/SetPalette/Draw2DRects stand-ins).

Proposed config/symbols.csv rows
0x00049E40,DrawBoostSprite,function,custom,likely,p230_rend,HUD sprite quad draw: spr=ESI shade=AL alpha on stack; NONMATCHING frame layout
0x0002ECC0,CreateEffectTargets,function,stdcall,likely,p230_rend,creates render targets at gm+0x310/+0x90/+0x130 and sets 15deg view window near 0.5 far 10000
0x00031E70,DrawBlurPartsSkinned,function,stdcall,likely,p230_rend,DrawBlurParts with matrix palette; view=EAX count=ECX 7 stack params; MATCH
0x004607C4,g_boostSpriteTex,data,,guess,p230_rend,texture used by DrawBoostSprite
0x003FCAE0,g_boostSpriteTint,data,CVec4,guess,p230_rend,multiplied with sprite colour in DrawBoostSprite
0x0054F444,g_spriteTuneA,data,float,guess,p230_rend,tuning float read by DrawBoostSprite
0x0054F45C,g_spriteTuneB,data,float,guess,p230_rend,tuning float read by DrawBoostSprite
0x0054F3D8,g_spriteTuneC,data,float,guess,p230_rend,tuning float read by DrawBoostSprite
0x004D9198,g_flareQuad,data,CFlareQuadVertex[4],likely,p230_rend,4 vertices stride 0x18 (x y z colour u v); g_flareCorners is its u,v view at +0x10

Pack problems / missing
- 0x49E40 was listed without a name; callers' site info was enough. The pack gave no type for the byte AL param and the stack float; had to read the call site.
- Pack said globals "no decl" for 0x4607C4 (texture ptr) / 0x3FCAE0 (CVec4) with no hint of type; Draw2DRects callee info was good.
- For 0x31E70 the pack did not flag that the d3d8ltcg inlined SetVertexShaderConstant (tri-branch + 0x35D6A8) and XGMatrixTranspose were library inlines; a ctxpack hint "unpcklps/unpckhps + movlps/movhps stores = XGMatrixTranspose" and "test [0x35D6A8]: D3DDevice_SetVertexShaderConstant inline" would have saved most of the time.
- CGraphicsManager graphicsmgr.h lacks fields at +0x450/+0x454 (pack shows them as raw g_graphicsManager+0x450).
