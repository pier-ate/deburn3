Batch p71_rend report

va | size | status | attempts | note
0x001C6A20 | 0xcf | MATCH | 3 | Set2DPrimitive; load of the 3rd table dword goes after the queue-flag block; flag store before count store
0x001C57C0 | 0xd8 | NONMATCHING | 8 | CFeCamera::Setup; regs/frame/offsets right; x/x divide uses xmm2 + stores +0x30/+0x34 first, orig copies via temp and uses xmm0/xmm3
0x001C5F40 | 0xdd | MATCH | 2 | SetupGradientRect (placeholder); (unsigned) casts give x87 _ftol2, FloatToInt gives cvttss2si
0x001C66F0 | 0xde | MATCH | 5 | CSpriteView::Reset; ResetNodeRect forceinline helper for +0 and +0x20; use a CFeBlockList* local so the used load stays after the stores
0x0002EBE0 | 0xd3 | NONMATCHING | 6 | InitBlurView; only scheduling (push esi, mask store, f84 store order)
0x00031010 | 0xdd | MATCH | 3 | RelocateBlurFile; EBX param direct once the driver's CVec4 locals moved into noinline helpers

Matched 4 of 6 (render2d_006 7->10, radialblur 8->9 matching).

New matching rules
- Non-LTCG _stricmp stub that is a naked leaf (skids.texdict.cpp) leaves XMM untouched, so Find's callers keep constants in XMM across it; use a C stub that calls g_fp (harness/render/radialblur.stricmp.nogl.cpp) to get per-use constant reloads like the original.
- float -> unsigned char via (unsigned char)(unsigned)f gives x87 + _ftol2; FloatToInt gives cvttss2si.
- To keep a store-before-load order against a hoisting scheduler, read through a separate pointer local (CFeBlockList *list = &rec->blocks) instead of rec->blocks.used.
- EBX param arrives re-homed whenever HarnessEntry has a CVec4 local, even if the call is in a noinline helper: move the CVec4 users into helpers (radialblur.drv.cpp QuadAligned/DirsAligned).

Split corrections: none.

Merge items (include/ additions/changes)
- include/frontend/fecommon.h: CFeCamera gained fields (m_views[2] SFeViewport, m_cur +0x40, m_fixed +0x61) and Setup's signature CHANGED to (CFeSpriteDef *out, const CVec2 *size, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot): this=ESI, out=EAX, size=ECX, pivot=EDI, anchor/colour on the stack (ret 8). The old (a,b,c,target) one was a wrong guess; updated src/frontend/screens/C_vt_003ABEFC.cpp's call (the caller was already 0/1) and its stand-in in harness/frontend/screens/C_vt_003ABEFC.drv.cpp. The argument mapping in that call (size=r.max, anchor=r.min, pivot=offset) is a value-preserving guess; the real mapping needs the 0x787C0 caller decompiled.
- include/frontend/feicons.h: added DrawFeCameraSprite (0x1C59A0, draw callback, not defined yet) and SetupGradientRect (0x1C5F40).
- include/cg1/twod.h: Set2DPrimitive. include/render/eatrax.h: CSpriteView::Reset. include/render/radialblur.h: SBlurView, InitBlurView, SBlurFile, RelocateBlurFile (+ include track/texdict.h).
- Callers still to write: 0xEAC60 calls SetupGradientRect (c0=ECX, spr, anchor, pivot, size, c1, style on the stack, ret 0x18); 0x15F10/0x538DB/0x6359D call CSpriteView::Reset with this in EAX; 0x310F0 calls RelocateBlurFile with the file in EBX.
- 0x1C59A0 (DrawFeCameraSprite) is declared but not defined in src; ltcgfull will need it.

Proposed symbols.csv rows
0x001C6A20,Set2DPrimitive,function,custom(esi=prim),medium,p71_rend,selects 2D primitive kind and queues render states
0x001C57C0,CFeCamera::Setup,function,custom(esi=this eax=out ecx=size edi=pivot stack anchor colour ret 8),medium,p71_rend,fills the camera backdrop sprite
0x001C5F40,SetupGradientRect,function,custom(ecx=c0 ret 0x18),medium,p71_rend,SetupScaledRect with two packed colours as inverse size
0x001C66F0,CSpriteView::Reset,function,custom(eax=this),medium,p71_rend,frees all pool blocks and clears the root node
0x0002EBE0,InitBlurView,function,custom(edi=view),medium,p71_rend,resets a blur view and looks up radialblurmask
0x00031010,RelocateBlurFile,function,custom(ebx=file),medium,p71_rend,offsets to pointers for a loaded blur file
0x001C59A0,DrawFeCameraSprite,function,callback,low,p71_rend,draw callback set by CFeCamera::Setup (not decompiled)
0x0075DC88,g_rsQueued,data,int,low,p71_rend,render-state queue flag for state id 0x42
0x0075DB60,g_rsCount,data,int,low,p71_rend,render-state queue count
0x0075DE20,g_rsList,data,int[],low,p71_rend,render-state queue ids (4-byte stride)
0x0075D5A8,g_rsValue,data,int,low,p71_rend,value of queued state 0x42

Context pack gaps
- ctxpack's CFeCamera::Setup extent listed as 4 params (a,b,c,target) from a wrong header decl; the real shape is this+eax+ecx+edi+2 stack.
- 0x1C5F40 pack called ECX "this"; it is a plain colour pointer (the function is a free __fastcall-like helper).
- The existing radialblur harness used skids.texdict.cpp whose naked _stricmp hides XMM clobbers.
