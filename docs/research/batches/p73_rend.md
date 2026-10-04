p73_rend report

va         | size  | status      | attempts | note
0x001C82E0 | 0xe4  | MATCH       | 5        | Set2DMode; each of the 4 state blocks declares its table temp inside the block (int vN = tab[mode]; if(!queued){list/queued/count}; value = vN). Removed the harness stand-in in render2d_006.drv.cpp (real fn now); decl added to cg1/twod.h
0x001C0680 | 0x10d | MATCH       | 2        | UiListExtent(list=EDX, out on stack); MaxF/MinF asm helpers; declare maxX, minX, maxY, minY in that order (FLT_MAX load order)
0x001C81C0 | 0x120 | NONMATCHING | 8        | Draw2DTriangles(tris=EAX, colour=ECX, origin/pts/uvs stack). Near-match: only register rotation (orig: batch count ESI, end EDX, temp EBX; mine EDX/EBX/ESI) and add order. Asm MinU helper reproduces the spilled cmova shape; do-while inner loop. Send to permuter
0x001C58A0 | 0xfd   | NONMATCHING | 4        | CFeCamera::SetupScaled; same x/x divide + operand-order problem as Setup 0x1C57C0 (divss xmm0,xmm2 copy-as-divisor; ratio loads). Convention/ret 0xC/frame match
0x001C0430 | 0xed   | NONMATCHING | 5        | BuildUiStrip; mine gets `and esp,-8` + thickness in XMM4 (orig entry-aligned EBP frame, XMM3, pointer-walk loop)
0x0004D990 | 0xf2   | NONMATCHING | 8        | MakeUVRect: it is a cdecl free function returning CUVRect through a hidden slot (not the CUVRect ctor); convention and caller-pop match, frame differs (orig `and esp,-8` esp-based frame with CVec2 temps; mine EBP frame; ECX/EDX on topLeft/size swapped)

New matching rules
- Spilled-operand `mov ebx,eax / sub eax,m / cmova ebx,m / mov r,ebx` min with locals at [ebp-N] = an inline-asm unsigned min helper (operands in memory), not a C ternary (C gives a branch). Written as __asm in a static __forceinline MinU (0x1C81C0) and reproduces the shape exactly.
- Queue-state setter blocks (Set2DMode): per-block `int v = tab[mode];` temp declared immediately before that block's queued-test reproduces the load/store interleave; all-up-front or inline-in-store forms do not.
- ctor-looking function that ends in `rep movsd` into [ebp+8] with caller-pop `ret` is a free function returning a struct (hidden slot first), not the ctor (0x4D990).

Split corrections: none.

Merge items (header owners)
- include/cg1/twod.h: added Draw2DTriangles (0x1C81C0) and Set2DMode (0x1C82E0) declarations.
- include/frontend/fecommon.h: added CFeCamera::SetupScaled (0x1C58A0).
- include/cg1/uilist.h: added SUiSegment, BuildUiStrip (0x1C0430), UiListExtent (0x1C0680).
- include/hud/hudwidget.h: added `CUVRect() {}` default ctor and `CUVRect MakeUVRect(texSize, size, topLeft)` (0x4D990). The CUVRect ctor stand-in in harness/hud/hud_standins.h is unchanged; hud_006.cpp still constructs via the ctor, but the game's callee is MakeUVRect (cdecl, hidden slot): hud_006's s_buttonUV initialiser (0x266790 region) should call MakeUVRect.
- harness/cg1/render2d/render2d_006.drv.cpp: removed the Set2DMode stand-in; added globals g_2dMode, g_2dModeTab0-3, g_rsQueuedTab, g_rsValueTab (placeholders; real layout: g_rsQueued/Value are one array indexed by render-state id, base 0x75DB80 / 0x75D4A0 + id*4; g_rsQueued/g_rsValue scalars in the same file are elements 0x42).
- src/render/radialblur.cpp, src/vehicle/vehicle_012.cpp declare Set2DMode themselves; their harnesses keep own stand-ins (unaffected).

Proposed symbols.csv rows
0x001C82E0,Set2DMode,function,custom(esi=mode),high,p73_rend,queues render states 3E 3F 4A 43 from mode tables
0x001C81C0,Draw2DTriangles,function,custom(eax=tris;ecx=colour;stack origin pts uvs),medium,p73_rend,2D triangle batch (prim 6)
0x001C58A0,CFeCamera::SetupScaled,function,thiscall-custom(esi=this;ecx=size;edi=scale;ebx=pivot;ret 0xC),medium,p73_rend,camera sprite with text scale at +0x28
0x001C0430,BuildUiStrip,function,custom(eax=segs;ecx=corners;xmm3=thickness),medium,p73_rend,thick line quad corners/uvs
0x001C0680,UiListExtent,function,custom(edx=list),high,p73_rend,max-min of 4 points per item
0x0004D990,MakeUVRect,function,cdecl(hidden ret slot; ecx=texSize;edx=size),medium,p73_rend,UV rect from texel coords (not the ctor)
0x004A1B5C,g_2dMode,data,,medium,p73_rend,current Set2DMode mode
0x004A1A90,g_2dModeTab0,data,,low,p73_rend,value for rs 3E
0x004A1AB0,g_2dModeTab1,data,,low,p73_rend,value for rs 3F
0x004A1B00,g_2dModeTab2,data,,low,p73_rend,value for rs 4A
0x004A1B34,g_2dModeTab3,data,,low,p73_rend,value for rs 43

Context pack issues
- 0x1C58A0 shown as unnamed with CFeCamera fields but no declaration: it is a CFeCamera method (this=ESI); pack gave no hint of the stack/param meaning.
- 0x4D990 pack called it a plain function; the existing harness/hud/hud_standins.h defined it as a CUVRect ctor, which the pack did not list (only found via grep of 0x54F800). Caller ctx shows `push 0x54f800` = hidden return slot.
- g_rs*/g_2dStateA names in the pack disagree with src decls (g_rsQueued is an array base 0x75DB80+id*4; the pack called 0x75dc78 g_rsQueued+0x20 etc.).
- tryfn prints the whole TU's diffs; no per-function filtering of the unified output (had to awk the file).
