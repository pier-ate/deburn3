p362_rend report

va | size | status | attempts | note
0x000459C0 | 0x51b | NONMATCHING | 6 | BlurSetup(int player [EAX], SBlurParams *p [EDI]); convention (EAX/EDI), prologue, racer fields via [ebx+0x73c610] now match; remaining diff: game keeps the ToMatrix result rows in xmm6/xmm3/xmm4 (+row1 spilled) and only rebuilds the matrix local for NormaliseLook; ours copies all four rows (frame 0xa8 vs 0xc8)
0x0004A740 | 0x6fb | not-attempted | 0 | BoostFlameDrawA: ~320 insns, heavily inlined (CVec4 Lerp via movaps/subps, inline-asm fsin/fcos, 0x30-byte vertex buffer with dozens of integer-move copies of floats, 4-vertex Draw2DTexturedStrip); no body written (no struct for the boost flame params; stack args 6)
0x00033740 | 0x7d2 | NONMATCHING | 3 | FlushFlareC (placeholder name), full body written in src/render/render_006.cpp; structure/clamps/colour pack/ghost loop follow the game, schedule differs from the first loads, frame 0x64 vs 0x54
0x00048C00 | 0xada | not-attempted | 0 | BoostFlameEdge: ~510 insns, float param in XMM2 + 3 stack args, rand/ftol inlined, Draw2DTriangles callee; no body written

Compile/regression: progress.py render_006 3/7 (was 3/6), render_022 2/3 (was 2/2); C_vt_003AB368 not touched.

New matching rules / observations
- `CMatrix v; v = f();` with `#pragma inline_depth(0)` calls CMatrix::operator= out of line (0x11xxx copy); the pragma is only usable where every inline is out-of-line in the game. Without the pragma and with `// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"`, 0x459C0's CVec4 helper calls inline (the game calls 13C10/11570/116A0/115C0/328B0 out of line): the inline-budget behaviour was not reproduced.
- Racer fields reached as `[ebx + 0x73c610]` with ebx = player*0x27E0: write a macro/expression `((View*)g_raceState.racerPool)[player].field` for every access, not a pointer local (a local gives edi=base+imul and [edi+0x2440]).
- Param order (int player, SBlurParams *p) gives player=EAX->ESI and p=EDI directly; (p, player) gave p=EBX.
- 0x33740: int clamp `if (x1 > w) x1 = w;` (not `w < x1`) reproduces `cmp ecx,edi; cmovg ecx,edi`; visible fraction `MinF(vis, 1.0f)` gives `minss`.

Split corrections: none.

Merge items (header owners)
- None applied to include/. Local additions only: SBlurParams / CBlurRacerView / BlurSetup are in src/render/render_022.cpp (no header); FlushFlareC + globals externs in src/render/render_006.cpp.
- Suggest adding to include/render/flare.h: `void FlushFlareC(); // 0x33740`, `extern CFlareVertex g_flareSunVerts[4]; // 0x4D9320 (stride 0x30)`, g_flareFade (0x45D180 float), g_flareAlpha (0x45D170 int), g_flareNoZ (0x45D188 bool), g_flareGhosts (0x41A4A4 bool).
- Suggest adding to include/render/radialblur.h: `bool BlurSetup(int player, struct SBlurParams *p); // 0x459C0 (player=EAX, p=EDI)`.
- Note: harness/render/render_006.drv.cpp now defines the table stand-ins g_flareGhostTab/g_flareGhostUV with made-up contents (only the layout matters); the real data live at 0x386A70 (12 x 0x18) and 0x3FB9E0 (8 x 0x20).

New harness files: harness/render/render_006.ftol2.nogl.cpp (copy of ai_014's _ftol2 stand-in). harness/render/render_022.drv.cpp and render_006.drv.cpp extended (callees: real vec4.cpp/app_001.cpp/render_005.cpp included with inline_depth(0) in render_022 driver).

Proposed symbols.csv rows
0x000459C0,BlurSetup,function,custom(player=EAX;p=EDI),low,p362_rend,radial blur set-up per player; fills block at g_currentView2+0x60; caller EntityMgr_Prepare 0x1AE620
0x00033740,FlushFlareC,function,cdecl,low,p362_rend,draws the sun flare quad and 12 ghosts; callers 0x1AE5F7 0x1AEA51
0x004D9320,g_flareSunVerts,data,,medium,p362_rend,4 CFlareVertex stride 0x30
0x0045D180,g_flareFade,data,,medium,p362_rend,float visible-fraction scaled fade
0x0045D170,g_flareAlpha,data,,low,p362_rend,int alpha byte of ghost colours
0x0045D188,g_flareNoZ,data,,low,p362_rend,bool: render state 0x8f = !flag
0x0041A4A4,g_flareGhosts,data,,low,p362_rend,bool: draw ghost sprites
0x00386A70,g_flareGhostTab,data,,medium,p362_rend,12 x {pos,size,r,g,b,uvSet}
0x003FB9E0,g_flareGhostUV,data,,medium,p362_rend,8 x 0x20 uv sets

Context pack gaps
- ctxpack listed g_playerCar as no decl but include/audio/sfxplayer.h declares it; 0x73C610 is racerPool[0]+0x2440 (stride 0x27E0 per player).
- Pack omitted that 0x33740 inlines a d3d palette release (g_pD3DDevice+0xF98) and the 0x45D188 flag feeding the first RwXbSetRenderStateOOL(0x8f); pseudo-C lost the `!flag`.
- No pack info for the BoostFlame vertex layout (0x30-byte stack vertices, 4 per strip) or for the table at 0x386A70.
