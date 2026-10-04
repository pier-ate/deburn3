Batch p69_rend report

va         | size | status        | attempts | note
0x0002FFE0 | 0xb8 | MATCH         | 2 | CGraphicsManager::DrawScreenQuad(const CVec4*, int) (this EAX, ret 8), src/render/radialblur.cpp. jbe needs `g_2dBatchCount > 0`; stand-ins HudBeginBatch/HudEndBatch need distinct bodies (ICF).
0x001C32C0 | 0xb8 | NONMATCHING   | 8 | CFeSpriteDef::SetupAnchoredRect; only register roles differ: with data/anchor/colour pinned stack (CONV_STACK) ours takes size=EDX, pivot=ECX (game size=EAX, pivot=ECX, anchor loaded to EDX). Without the pins ours takes anchor=EAX and size on the stack.
0x000314F0 | 0xc3 | not-attempted | 0 | budget (needs CEATrax-like struct at edi, 0x1B06E0 stand-in with realign16, 2 loops over byte tables at +0x4AC/+0x4B2).
0x0003FE10 | 0xc3 | MATCH         | 4 | CopyViewBlock(const void *src, void *dst) (dst EAX, src EDX), member-wise copy of 4 matrices (rep movsd), 24-byte record (mov pairs), 5 CVec4, 1 dword. Declaration order (src, dst) was the fix (dst,src gave swapped EAX/EDX). Lives in NEW src/render/water_copyview.cpp (see split corrections).
0x0002F260 | 0xc5 | MATCH         | 3 | InitGlassOverlay(CGraphicsManager*) __stdcall (placeholder name), src/render/radialblur.cpp. Sixteen separate byte stores (a loop merges into dword/word stores).
0x001C1670 | 0xca | MATCH         | 2 | CFeNode::ApplyClip; savedPos = clip[0] + clip[1]*pos; savedSize = clip[1]*size; savedColour = colour * *(CVec4*)(clip+2).

Counts: 4 MATCH / 5 attempted / 6 assigned. progress: radialblur 8/10, water 4/6 + water_copyview 1/1, render2d_005 20/26 (no regressions).

New matching rules
- Real callee in the same LTCG unit that never writes EAX lets the callers keep that pointer in EAX across the call; the game's callers (0x405F0) keep it in EBP (callee treated as clobbering). Moving the definition textually after the callers did not help; fix: define the callee in its own src file/TU (own harness driver) and keep a clobbering stand-in in the caller's harness (0x3FE10 / 0x405F0).
- Two-register-in/EDX-skipping callee (rep movs busy ECX): swapping the DECLARATION order of two scratch pointer params swaps their EAX/EDX roles (0x3FE10: (src,dst) gives dst=EAX, src=EDX). Callers must swap their argument order to keep semantics.
- `if (unsignedGlobal)` gives `je`; `if (g > 0)` on an unsigned global gives `jbe` (0x2FFE0).
- Consecutive constant byte stores (16 x `self[k]=1`) are merged into dword/word stores if written as a loop; write explicit statements to get the game's per-byte stores (0x2F260).
- Stand-in for a callee-saved EDI param (0x2EBE0): `int n = g_sink; g_fp(); v[0]=n; g_s1=n; v[1]=n; g_s2=n; ...` (local with MORE uses than the pointer so the pointer takes EDI and the caller's own pointer moves to EBP).
- Inlined float vector from CVec4-without-ctor: set .x/.y/.z/.w; the game stores 0.5,0.5,0.5 then 1.0 from pooled literals.

Split corrections
- 0x3FE10 CopyViewBlock was placed in its own file src/render/water_copyview.cpp (harness/render/water_copyview.drv.cpp) as a harness workaround (same-unit callee visibility, see rules). Original TU range is still water (0x3D9E0-0x42B00); if the coordinator prefers, merge back into water.cpp once the clobber visibility is solved (then restore the stand-in-free water.drv.cpp). harness/render/water.drv.cpp keeps a stand-in CopyViewBlock(const void *src, void *dst) so water.cpp's callers stay matching.
- Note: tryfn.py on 0x3FE10 resolves to the water TU and reports a false MATCH on the stand-in; verify with `python tools/harness.py src/render/water_copyview.cpp harness/render/water_copyview.drv.cpp --flags "..." --show`.
- 0x2F260/0x2FFE0 are called with g_graphicsManager (0x4D6170): they are CGraphicsManager-related; 0x1D0/0x270 are the two blur view blocks (BeginView aux).

Merge items for header owners (additions only)
- include/render/graphicsmgr.h: added `void DrawScreenQuad(const struct CVec4 *colour, int mode);` to CGraphicsManager (0x2FFE0).
- include/render/radialblur.h: added `bool __stdcall InitGlassOverlay(CGraphicsManager *gm);` (0x2F260).
- Signature change in water.cpp (local prototype only): CopyViewBlock(const void *src, void *dst) (was (dst, src)); callers in water.cpp updated (SetViewTransforms, ReflectView); harness/render/water.drv.cpp stand-in updated. Any other TU declaring CopyViewBlock: none found (grep src include harness).
- New harness files: harness/render/radialblur.hud.cpp (HudBeginBatch/HudEndBatch/Flush2D/Set2DMode/Draw2DFlatRects/g_2dBatchCount stand-ins), harness/render/radialblur.texdict.cpp (real CTexDict::Find via render/skids.texdict.cpp), harness/render/water_copyview.drv.cpp. render2d_005.drv.cpp: removed the ApplyClip stand-in (real now in src), added FeDrawAnchoredRect (0x1C35B0) and FeSpriteFunc_1C4A60 stand-ins and HarnessEntry case 21.
- src/cg1/render2d/render2d_005.cpp declares FeSpriteFunc_1C4A60 (also declared in src/frontend/widgets/C_vt_003AB5A8.cpp with the same signature) and FeDrawAnchoredRect (new, not yet defined in src: draw callback 0x1C35B0, undecompiled; ltcgfull will need a definition).

Proposed symbols.csv rows
0x0002FFE0,CGraphicsManager::DrawScreenQuad,function,thiscall-eax,medium,p69_rend,fills the camera area with colour*(0.5 0.5 0.5 1) in 2D mode table[mode]
0x0002F260,InitGlassOverlay,function,stdcall,medium,p69_rend,looks up UnbrokenGlass/CrackedGlass/SmashedGlass/VehicleUnderside; resets blur views and slot table
0x0003FE10,CopyViewBlock,function,custom(eax=dst edx=src),high,p69_rend,member-wise copy of the 0x174-byte camera block
0x001C1670,CFeNode::ApplyClip,function,thiscall-ecx,high,p69_rend,saved rect/colour = clip * node; recurses over children
0x001C35B0,FeDrawAnchoredRect,function,cdecl,low,p69_rend,draw callback of SetupAnchoredRect (not decompiled)
0x0004D6C90,g_blurSlotTable,data,,low,p69_rend,reset by 0x30150 (sentinel -1 -> 0)

Context pack gaps
- Pack gave Set2DMode/Draw2DFlatRects/HudBegin stand-ins from other TUs but no hint that CTexDict::Find real copy is available via render/skids.texdict.cpp.
- ctxpack/tryfn: tryfn resolved 0x3FE10 to water.cpp and reported MATCH from the stand-in after the definition moved to another file (false positive).
- Pack for 0x2FFE0 listed `this` as register-only; the first stack arg is a CVec4* and second is the mode (callers: push 1; push ptr).
- Pack's SetupAnchoredRect "this" convention note was right; register roles (size EAX, pivot ECX) are the unsolved part.
