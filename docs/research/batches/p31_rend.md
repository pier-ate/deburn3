Batch p31_rend report

va         | size  | status         | attempts | note
0x00032D80 | 0x3b  | MATCH          | 3        | SetFlareTextures(tex=EAX, arg=ECX, tex2 stack): CONV_STACK(tex2); harness render_006.texdict.cpp (real CTexDict::Find + _stricmp)
0x00032C40 | 0x55  | NONMATCHING    | 5        | TransformVec3Array(m,dst,src,n) cdecl; game hoists rows to xmm4-6 via ESI, AE frame (push esi/edi, no and esp), x,y,z order; ours z-first, and esp,-16
0x00032CA0 | 0xdb  | NONMATCHING    | 4        | InitFlareQuad; stores + CVec2 stack round trip (struct copy through CVec2 local) match; temp regs ECX/EDX vs ours EAX/ECX; AE frame (sub esp,8) matches via ALIGN_PROVIDER in driver
0x000F8590 | 0x106 | MATCH          | 5        | SetupTextSprite (__stdcall, spr=ESI,pos=EBX,pivot=EDI; text param declared `const wchar_t *volatile` to keep it on the stack; if/else for width/uScale/fn; uScale initialised 0 before the if)
0x000F8480 | 0x107 | NONMATCHING    | 4        | MeasureFontText(text=EAX): body/regs match, but frame: ours AE (sub esp,8) vs original `and esp,-8; sub esp,0xc` (caller 0xF8590 matches with and esp,-16 yet the callee is not AE in the original; ALIGN-free driver tried)
0x00033130 | 0x607 | not-attempted  | 0        | FlushFlareA: out of tool-call budget. Map below.

FlushFlareA notes (for the next attempt):
- Globals (all .data): 0x45D128 g_flareTex (C2DTexture*, copied to g_2dBoundTexture 0x75DB70), 0x45D164 tex2 (copied to 0x75DB74),
  0x45D12C/0x45D130 int width/height (cvtsi2ss), 0x45D134 float half-width, 0x45D178 float aspect, 0x45D168 byte "skip" flag, 0x45D174/0x45D18C counters (mod 10),
  0x45D180 float, 0x45D188 byte (occlusion query result), 0x4D9200/4/0x4D9408/0C projected centre factors, 0x4D9220/24/28 colour floats (packed ((FF..|r)<<8|g&ff)<<8|b&ff),
  vertex array 0x4D9240 (4 x 0x30: xyz, rhw @+0xC, colour @+0x10, uv @+0x14, uv2 @+0x1C), corner table 0x4D91A8 (4 x 0x18).
- Callees: 0x32930 (EAX = CMatrix copy of g_graphicsManager+0x620..0x650 at esp+0x80, transforms in place), 0x32C40 (rows transform, called (m, p, p, 4)), 0x11640 CVec4::Normalise x4,
  0x189660 x4 (eax,ecx + stack, ret 4), 0x15750 RwXbSetRenderStateOOL x8, 0x313a0 BlurSlotSet x6, 0x11000 vector ctor iterator x2 (ret 0x10), 0x1D7D50 DrawPrimitiveUP-like (8,4,0x4D9240,0x30),
  D3D: 0x34DF40 / 0x34DFE0 / 0x34E040 (query begin/end/GetData: GetData fail path compares 0x88760828), RwXbSetVertexShader/PixelShader from g_graphicsManager+0x458/0x45C.
- Alignment: `and esp,-16` frame, calls 0x11640/0x32930/0x32c40 (8-aligned frames).

New matching rules
- A __stdcall free function whose pointer params must sit in EBX/ESI/EDI while a pointer param read twice after a call stays on the stack: declare that one param `T *volatile p` (works for stdcall definitions; 0xF8590 text).
- Writing `if (w > 0) {a;b;c} else {d;e}` as explicit if/else (with the zero default declared before the if) gives the original's block order and keeps the 1.0 constant register live; a default-then-override pattern flips block order and register choice.
- Storing a CVec2 temporary into two plain floats of a non-aligned struct needs a struct copy: `CVec2 t(0,0); *(SUv *)&g.u = *(SUv *)&t;` (SUv = {float u,v}) gives the movss [esp]/mov ecx,[esp] round trip; direct float stores or t.x/t.y copies do not.
- `__declspec(align(8))` of CVec2 overrides #pragma pack(4): a CVec2 member cannot be placed at a 4-aligned offset.

Split corrections: none new (FlushFlareA extent 0x33130-0x33737 per pack; 0x33270 is a false start inside it, add to config/function_starts_vtable_agent.csv removal).

Merge items (new files / additions)
- NEW include/frontend/fetext.h (CTextSprite, MeasureFontText, SetupTextSprite).
- NEW include/render/flare.h (CFlareVertex, CFlareCorner, flare globals, TransformVec3Array, InitFlareQuad, SetFlareTextures).
- NEW src/frontend/render/render_005.cpp, harness/frontend/render/render_005.drv.cpp, src/render/render_006.cpp, harness/render/render_006.drv.cpp, harness/render/render_006.texdict.cpp.
- fetext.h redeclares `extern CFont *g_font` (same as feicons.h).

Proposed symbols.csv rows
0x000F8480,MeasureFontText,function,custom(text=EAX),likely,decomp p31_rend,width of a string in g_font in texture units; NONMATCHING frame
0x000F8590,SetupTextSprite,function,__stdcall(spr=ESI;pos=EBX;pivot=EDI;h;text;maxW),likely,decomp p31_rend,fills a CTextSprite
0x00032C40,TransformVec3Array,function,cdecl,likely,decomp p31_rend,dst[i]=m0*x+m1*y+m2*z
0x00032CA0,InitFlareQuad,function,cdecl,likely,decomp p31_rend,resets flare quad UVs/corners/state
0x00032D80,SetFlareTextures,function,custom(tex=EAX;arg=ECX;tex2 stack),likely,decomp p31_rend,stores flare textures; looks up envmapsun
0x00033130,FlushFlareA,function,cdecl,likely,decomp p31_rend,draws flare A (not decompiled)
0x0045D128,g_flareTex,data,C2DTexture*,likely,decomp p31_rend,
0x0045D12C,g_flareWidth,data,int,low,decomp p31_rend,
0x0045D130,g_flareHeight,data,int,low,decomp p31_rend,
0x0045D138,g_flareArg,data,int,low,decomp p31_rend,
0x0045D164,g_flareTex2,data,void*,low,decomp p31_rend,copied to 0x75DB74
0x0045D184,g_flareSunTex,data,CTexture*,likely,decomp p31_rend,"envmapsun"
0x0045D18C,g_flareFrame,data,int,low,decomp p31_rend,
0x004D9240,g_flareVerts,data,CFlareVertex[4],likely,decomp p31_rend,
0x004D91A8,g_flareCorners,data,CFlareCorner[4],likely,decomp p31_rend,

Context pack corrections
- Callee 0x32d80's pushed stack arg comes from the caller's `push eax` before the Find call (pack showed it right; its meaning (tex2) was not stated).
- MeasureFontText's caller 0xF8590 pack alignment line says callee is not AE; the harness (ALIGN rules) makes it AE regardless; no recipe in RULES for a non-AE callee of a `and esp,-16` caller that is in the same TU.
- Pack did not list that harness render_006 needs a CTexDict::Find stand-in: harness/render/skids.texdict.cpp is the template.
