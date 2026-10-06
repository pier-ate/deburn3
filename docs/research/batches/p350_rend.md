p350_rend report (4 functions assigned, 0 MATCH, 4 NONMATCHING; all four compile and are in src/)

!! REGRESSION TO DECIDE: src/render/sparks.cpp now defines the real DrawScrapes (0x453F0) and the stand-in was removed from
   harness/render/sparks.drv.cpp. CScrapeMgr::Render (0x44E70) was MATCH and now differs by ONE instruction: `mov ecx,edi` where the
   game has `mov edx,edi` (count param in ECX vs EDX at the DrawScrapes call). It goes away when DrawScrapes matches. To restore
   Render's MATCH, put the old stand-in (DrawSinkTake + DrawScrapes, see git history of sparks.drv.cpp) back and wrap the new
   DrawScrapes body in src in #if 0. All other previously matching functions in render_016, C_vt_003AB368 (9) and sparks are
   unchanged (checked with tryfn).

va | size | status | attempts | note
0x00042BC0 | 0x460 | NONMATCHING | 3 | DrawGlowPool(CGlowPool *pool, C2DTexture *tex) cdecl. Instruction stream and flow match; only stack-slot assignment differs: frame 0x1a4 vs 0x1e4 (the ToMatrix hidden temp sits at the top, 0x1b0, in the game), r/a vector slots 0x190/0x1a0 swapped. Fixed: colour bytes use `(int)f & 0xff`, not (unsigned char). Harness: render_016.deps.cpp (real vec4.cpp + app_001.cpp), render_016.ftol2.nogl.cpp, stand-ins in render_016.drv.cpp.
0x00049FD0 | 0x49f | NONMATCHING | 1 | BoostFlameSide2: loops, calls, inlined Set2DTexture+Flush2D, arithmetic match; regalloc differs: y arrives in XMM7 (game XMM5, our body hoists g4CC/g4C0/g3DC/sx before first use of y), spr in ESI (game EDI), constants 0.125/8.0 hoisted differently. Stand-in removed from flames.cpp; new stand-ins in C_vt_003AB368.strip.cpp.
0x000453F0 | 0x4c5 | NONMATCHING | 4 | DrawScrapes: same instructions (render-state switch, strip build, FloatToInt colour pack, RwXbDrawWithState(6,2n,verts,0x18)); differs in registers: game count=EDX, const 1=ECX (guard test `mov al,[g]; mov ecx,1; test cl,al`), 0=EDI; ours count=ECX, 1=EDI, 0=EBX. See the regression note above.
0x0004D310 | 0x4ed | NONMATCHING | 4 | CBoostBarWidget::UpdateGlow drafted from disasm. idx pushed instead of EAX at the six UpdateBoostMessage sites (that callee is NONMATCHING), frame 0xb4 vs 0x74, CVec2 temporaries not reproduced. Using CVec2/CVec4 locals made InitGlow (0x4B1C0) regress (R11), so scalars are used.

New rules
- (p350) A float param landing in a higher XMM than the game (BoostFlameSide2 y: XMM7 vs XMM5) is decided by which globals the body hoists before y's first use; not fixable by statement order alone (R8c).
- (p350) core/ftoi.h FloatToInt gives the game's `movss [slot],xmm; cvttss2si eax,[slot]` colour conversions (DrawScrapes pack); a by-value float helper with `(int)` gives x87 _ftol2 instead. Together with `& 0xff` per component (alpha unmasked).
- (p350) Adding CVec2/CVec4 locals to a decompiled caller (UpdateGlow) moved the callee InitGlow (two calls down) from this=EAX to a stack `this` (R11 applies transitively through UpdateBoostMessage); write such locals as scalars until the callee chain matches.
- (p350) A count param arriving in EDX with ECX holding the constant 1 at entry (`mov ecx,1; test cl,al` static-guard form): our build puts 1 in EDI and count in ECX; unsolved (tried CONV_STACK on the stack params, `int total = count` copy).

Split corrections: none. The 0x49FD0 extent (0x49F bytes, ends at int3 0x4A46F) and 0x453F0 extent (ends ret 0x458B4) are right. 0x458C0 (CVec4 divide by scalar, 0x42 bytes) follows DrawScrapes and is outside this batch.

Merge items (headers; additions only)
- include/render/glowpool.h: added `#include "cg1/twod.h"` and `void DrawGlowPool(CGlowPool *pool, C2DTexture *tex);` (owner of render/glowpool.h).
- No other header changed. New externs are declared locally in the src files: g_glowViewBlock (0x7592A0), g_bf3DC/3E0/40C/43C/468/478/488/4C0/4CC (0x54F3DC.. flame tuning floats), g_boostFlameTexTable (0x460848, 41 textures), g_scrapeVerts (0x754820), g_d3dDirtyFlags/g_d3dVSConstShadow/g_2dVSConst/g_2dPrimTable/g_2dPrim/g_2dVerts (duplicates of render2d_006.cpp statics: Flush2D is inlined into BoostFlameSide2).
- Harness files added: harness/render/render_016.{deps,ftol2.nogl}.cpp, harness/render/C_vt_003AB368.{strip,sfx}.cpp. Edited: render_016.drv.cpp (appended), sparks.drv.cpp (removed DrawSinkTake/DrawScrapes stand-in, added vertex buffer/RwXbDrawWithState), C_vt_003AB368.flames.cpp (removed BoostFlameSide2 stand-in), C_vt_003AB368.drv.cpp (removed UpdateGlow stand-in). Callers of the old stand-ins elsewhere: none found.

Proposed symbols.csv rows
0x00042BC0,DrawGlowPool,function,cdecl,medium,p350_rend,"(CGlowPool *pool, C2DTexture *tex); caller-pop; draws camera-facing glow quads via RwXbDrawWithState(8,4,verts,0x18)"
0x00049FD0,BoostFlameSide2,function,custom (y=XMM5 + 3 stack),medium,p350_rend,"flame side strip: two 5-segment triangle strips per texture, repeats until length used"
0x000453F0,DrawScrapes,function,custom (count=EDX + 2 stack),medium,p350_rend,"draws scrape trails as triangle strips, RwXbDrawWithState(6,2n,0x754820,0x18)"
0x0004D310,CBoostBarWidget::UpdateGlow,function,custom (this=EAX + dt stack ret 4),medium,p350_rend,"updates 6 boost messages, plays sound cue, animates glow sprites"
0x00754820,g_scrapeVerts,data,,medium,p350_rend,"scrape strip vertex buffer, 0x18-byte vertices"
0x007592A0,g_glowViewBlock,data,,low,p350_rend,"pointer to a block with the near plane at +0x80 (DrawGlowPool)"
0x00460848,g_boostFlameTexTable,data,,medium,p350_rend,"41 texture pointers used by BoostFlameSide2 (index (int)(l10*v0) % 41)"
0x00387E94,g_scrapeVOffsets,data,,medium,p350_rend,"rdata pooled floats 0,0.25,0.5,0.75 (scrape texture strip per variant; also 1.0, 2.2369 follow)"

Context pack gaps
- 0x7592A0 and 0x754820 had no names/types; the pack called 0x754820/0x754830 "g_envEuStaticFlags+0x8/+0x18" (wrong: it is the scrape vertex buffer).
- The pack did not say 0x49FD0's caller convention for spr (stack) vs the stand-in; and gave no CHudSprite offsets for [edi+0x10] (colour).
- DrawGlowPool/BoostFlameSide2 callers pass the pool+texture as (pool, tex): the pack's caller line shows push order only.
- tryfn prints all differing functions in a TU, not only the requested one (output is long).
