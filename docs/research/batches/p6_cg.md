Report p6_cg (Sonnet). Files: src/cg1/render2d/render2d_001.cpp (new), src/cg1/render2d/render2d_006.cpp,
harness/cg1/render2d/render2d_001.drv.cpp (new), harness/cg1/render2d/render2d_006.drv.cpp (rewritten driver, stand-ins inside it).
progress.py: render2d_001 3/3, render2d_006 7/12 (was 2/3; 5 new matches), render2d_005 12/12 and online_010 2/7 unchanged.

va | size | status | attempts | note
0x001BF590 | 0xa2 | MATCH | 5 | CSphereTree::RemoveChild (sphere tree, see split corrections)
0x001BF640 | 0x91 | MATCH | 3 | CSphereQueryTree::Query
0x001BF6E0 | 0x7e | MATCH | 3 | CSphereQueryTree::Visit
0x001C69C0 | 0x5f | MATCH | 2 | Flush2D (the D3D NotInlineFast stand-in must be the pinned fastcall itself)
0x001C6850 | 0x66 | NONMATCHING | 9 | CFeTexDict::Alloc: orig puts the empty-free-list return first, heap in ECX/list in EDX; mine has the layout inverted
0x001C6320 | 0x78 | MATCH | 2 | Apply2DPoolFlags (rec=EDI, prev=EDX)
0x001C67D0 | 0x7f | NONMATCHING | 6 | CSpriteView::Render: only the epilogue differs (orig pops after the final Flush2D/HudEndBatch calls, mine hoists the pops above them)
0x001C6660 | 0x8d | NONMATCHING | 9 | InitSpriteView: orig computes the node-pool bytes early in EDI and spills totalSize-poolBytes into a dead arg slot; mine keeps nodeCount/totalSize live and recomputes
0x001C83D0 | 0x91 | MATCH | 2 | Set2DStateB (index=ESI)
0x001C8470 | 0x94 | MATCH | 4 | Set2DStateA (index=ESI)
0x001C6920 | 0x97 | MATCH | 2 | Pack2DColour (FloatToInt per component)
0x001C5E70 | 0xc2 | NONMATCHING | 9 | CFeSpriteDef::SetupScaledRect: scheduling after the pos computation (orig loads the draw table entry earlier and uses ESI); 18 differing lines
Counts: 8 MATCH / 12 attempted / 12 assigned.

New matching rules
- A render-state queue helper written as a shared inline with a value parameter (QueueState(id, tab[index])) does NOT match 0x1C8470/0x1C83D0. The original has radialblur's BlurSlotSet body open-coded: value loaded into a local before the queued test, then stores in the order queued=1, list[count*4]=id, count++ (g_blurSlotQueued[id*4]). Two calls differing in one argument: `if (flag & 8) F(1); else F(0);` (a `? 1 : 0` gives shr/and).
- The header intrusive-list helpers (SListLink::Unlink/InsertAfter) do not match 0x1BF590: write the pointer stores open-coded. Free-list insert order that matches: link->m_next = head->m_next; link->m_prev = head; head->m_next->m_prev = link; head->m_next = link (head->m_next reloaded, no cached local). Dirty-list unlink: parent->m_dirtyLink.m_prev->m_next = parent->m_dirtyLink.m_next; ...m_next->m_prev = ...m_prev (read through the node each time).
- A scratch output buffer of unknown type: derive its size from the callers' `sub esp,N` (frame minus the body's own slots). SphereTest's out is 48 bytes, 16-aligned (3 x CVec4); that alone gives the `and esp,-16` frame. Do NOT add an aligned local to the callee stand-in, it changes the frame.
- A callback through a data member of this (`call dword [ebx+0x54]`, caller-pop, args pushed node,result,&out,ctx) is a plain cdecl function pointer, not a vtable call (the context pack labels it "vcall slot 21").
- `convprobe.py match <src> <drv> --target 0xVA=Sym ...` prints DIFF/SAME for each stand-in's register set; run it before touching a function. CPool::Init stand-in recipe (align=EAX, size=EBX, this=ESI, 3 stack args, ret 0xC): CONV_STACK on count/init/memory, use them BEFORE the first opaque call, one local live across calls (takes EDI), size twice after, `this` several times (ESI = most used).
- SaveRect (this=EDI) stand-in: a local loaded from a global before the first call and used 3 times after takes ESI, `this` used 2-3 times takes EDI. A CVec4 local in this stand-in turns every caller into an `and esp,-16` frame: only add one when the original caller has it.
- Stack params the original only copies (`mov edi,[ebp+0x10]; mov [eax+0x20],edi`) are declared int, not float (float gives movss); SetupScaledRect.
- `pos = *anchor - *pivot * *size;` (CVec2 operators) reproduces the temp/copy pattern of the CFeSpriteDef setups; building white as four separate stores x,y,z,w then `colour = white` (movaps) gives the original's ascending stores.
- A pinned (PIN_FUNC) __fastcall gets `push ecx`/`pop ecx` spill slots where the original reuses dead stack-arg slots (0x1C6660): the original was not address-taken. Free __fastcall instead, but LTCG then moves totalSize/nodeCount to EAX/EBX unless the nodeBytes computation stays early (unresolved).

Split corrections
- 0x001BF590-0x001BF760 belongs to the sphere-tree TU (tu 542, online_010, 0x1BEEF0-0x1BF590): extend tu 542 to end at 0x1BF760 (RemoveChild 0x1BF590, Query 0x1BF640, Visit 0x1BF6E0); the 2D library proper starts at 0x1BF760. The three functions are in render2d_001.cpp as the task assigned; move them to online_010.cpp when the split changes.

Merge items (all additions)
- include/cg1/spheretree.h: CSphereTree::RemoveChild decl; SSphereHit (3 x CVec4), SphereQueryFn, SphereTest decl (0x1B0820, node=EAX query=ESI out=stack, caller-pop, math_001 TU); class CSphereQueryTree : CSphereTree (m_44, m_48, m_query +0x4C, m_50, m_callback +0x54, m_ctx +0x58; Query 0x1BF640 this=EDI query=EAX fn=ECX ctx=EDX; Visit 0x1BF6E0 this=ECX ret 8).
- include/cg1/twod.h: Set2DStateA/B, Apply2DPoolFlags, Pack2DColour, InitSpriteView declarations plus forward declarations of CFeHeapLayer, CSpriteView, CVec4.
- include/frontend/feicons.h: CFeSpriteDef::SetupScaledRect (0x1C5E70; this, anchor, invX, invY, style on the stack, ret 0x14; size=ECX, pivot=EDX).
- render/eatrax.h CSpriteView vs hud CHudView (already a MERGE ITEM there): this TU casts view+0x18 to CPool and pools to CFeHeapLayer* (16-byte records {mode, blocks.heap, blocks.used, m_0C}; mode bit 0 = hidden).

Proposed config/symbols.csv rows
0x001BF590,CSphereTree::RemoveChild,func,"this=ecx node=stack ret 4",likely,p6_cg,"matched in harness; frees a parent whose child count hits 0"
0x001BF640,CSphereQueryTree::Query,func,"this=edi query=eax fn=ecx ctx=edx",likely,p6_cg,"matched in harness"
0x001BF6E0,CSphereQueryTree::Visit,func,"this=ecx node=stack mode=stack ret 8",likely,p6_cg,"matched in harness; recursive"
0x001C69C0,Flush2D,func,cdecl,likely,p6_cg,"matched in harness"
0x001C6320,Apply2DPoolFlags,func,"rec=edi prev=edx ret=eax",likely,p6_cg,"matched in harness"
0x001C6660,InitSpriteView,func,"totalSize=ecx nodeCount=edx view,numPools,layers,mem=stack ret 0x10",likely,p6_cg,"NONMATCHING"
0x001C83D0,Set2DStateB,func,"index=esi",likely,p6_cg,"matched in harness"
0x001C8470,Set2DStateA,func,"index=esi",likely,p6_cg,"matched in harness"
0x001C6920,Pack2DColour,func,"colour=ecx ret=eax",likely,p6_cg,"matched in harness; 0xAARRGGBB from CVec4"
0x001C5E70,CFeSpriteDef::SetupScaledRect,func,"this,anchor,invX,invY,style=stack size=ecx pivot=edx ret 0x14",likely,p6_cg,"NONMATCHING (scheduling)"
0x001B0820,SphereTest,func,"node=eax query=esi out=stack",likely,p6_cg,"callee of Query/Visit; out is 48 bytes"
0x001C82E0,Set2DMode,func,"mode=esi",low,p6_cg,"callee of Apply2DPoolFlags"
0x001C63A0,Step2DPool,func,"acc=eax rec=esi ret=eax",low,p6_cg,"callee of CSpriteView::Render"
0x001C6500,Draw2DPool,func,"rec=eax",low,p6_cg,"callee of CSpriteView::Render"
0x001C17F0,InitPoolView2D,func,"size=eax layers=ecx view=edx",low,p6_cg,"callee of InitSpriteView"
0x0034F9A0,D3DDevice_SetVertexShaderConstantNotInlineFast,func,"reg=ecx data=edx count=stack ret 4",likely,p6_cg,"Flush2D calls it with (0xBE, 0x4A1AE0, 8)"
0x004A1B20,g_2dStateA,data,int,low,p6_cg,"Set2DStateA current index; tables 0x4A1B24 / 0x4A1B68"
0x004A1B64,g_2dStateB,data,int,low,p6_cg,"Set2DStateB current index; table 0x4A1B54"
0x004A1AD0,g_2dPrim,data,int,low,p6_cg,"index into the 12-byte primitive table 0x3A7C28"
0x004A1AE0,g_2dVSConst,data,unsigned[8],low,p6_cg,"vertex shader constants pushed by Flush2D; g_2dTexelBias is +0x18"
0x00752F78,g_2dVerts,data,C2DVertex[],low,p6_cg,"24-byte vertices"
0x003A7BCC,g_2dRectDraw,data,PFN_FeSpriteDraw[],low,p6_cg,"draw callbacks indexed by style (SetupScaledRect)"

ctxpack corrections / gaps
- 0x1BF6E0 and 0x1BF640 "vcall slot 21" is a function-pointer member at this+0x54 (cdecl, caller-pop), not a vtable call. The pack did not say that 0x1BF590..0x1BF760 is sphere-tree code (spheretree.h's CSphereTree has the same list fields).
- No stand-in/decl was listed for 0x1B0820 (SphereTest), 0x1C63A0, 0x1C6500, 0x1C17F0, 0x34F9A0; the 0x1C82E0 stand-ins found live in other TUs' harnesses with different register roles.
- Nothing hints that 0x1B0820's out buffer is 48 bytes; found by comparing frame sizes (`sub esp`).
- Field offsets for 0x1C6660 did not note that view+0x18 is a CPool (CSpriteView pad18) and that the 16-byte pool records are CFeHeapLayer.
- The g_blurSlot* arrays (radialblur.h) are the queue behind 0x1C8470/0x1C83D0; the pack showed them as unnamed "+0x30?" globals.
- tools/variants.py replaces from `// FUNCTION: <va>` to the NEXT `// FUNCTION:` marker: any static/helper declared between two annotated functions is lost in a variant; keep helpers above the first annotated function. Also a variants run takes >2 minutes for 4 variants (use a background run).
