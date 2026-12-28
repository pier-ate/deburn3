p257_rend report

va | size | status | attempts | note
0x0003D690 | 0x1F2 | NONMATCHING | 8 | CGraphicsManager::OpenRenderWare. Game keeps constant 0 in EBX (cmp al,bl / push ebx / byte stores of 0); ours picks 1 in EBX (test al,al, immediate 0 stores). Inlined GetDepthStencilSurface2 uses cmp ecx,ebx in the game, test ecx,ecx here. PAL 60Hz/50Hz arms laid out in the opposite order. Rest of the structure, store order and calls match. Tried: ternary vs if for flags, refresh/flags order, mode field store orders, AV-pack compare form, stdcall Clear/Swap stand-ins (needed: real lib gave them register args), forceinline GetDepthStencilSurface2 stand-in. Permuter candidate.
0x00039D60 | 0x200 | MATCH | 3 | SetBlurPassStates (render_009)
0x00041270 | 0x210 | MATCH | 1 | SetPlainTexturedPassStates (water)
0x00039140 | 0x279 | MATCH | 2 | ResetBlurPassStates (render_009)
Matched 3 / attempted 4 / assigned 4. progress.py: graphicsmgr 3/5, render_009 3/4, water 6/11 (no regressions: 3d4a0/3d620/3d500, 38c60, five water functions still MATCH).

New matching rules
- Deferred RW-state inline sequences (RwXbSetRenderState / RwXbSetStageState from rwcore.h) reproduce directly; id order = order of the `mov [eax*4+0x75de20], id` queue stores; the value store of statement N sits after the dirty-flag cmp of statement N+1 (hoisted), so read ids from the queue stores, not the value stores. Texture stage value base 0x75D740 [type][stage], RS value base 0x75D4A0, RS dirty 0x75DB80.
- A 4-float vector constant passed by pointer that the game builds through four stack temps then int-copies (sub esp 0x20, movss x4, mov eax/ecx/edx,[esp+..]) = `SConst4 t(a,b,c,d); SConst4 c = t;` with an unaligned 4-float struct with a 4-arg ctor (0x39D60). A single `SConst4 c(...)` or float[4] stores directly (sub esp 0x10).
- A local struct declared inside the function puts its ctor mangling (..SetBlurPassStates..) into the map and makes tools/harness symbol lookup ambiguous: declare helper structs at file scope.
- Real d3d8ltcg.lib inlines SetStreamSource/Release when the arguments are constants (SetStreamSource(0,NULL,0)), while the game calls them out of line (stdcall). Use opaque stdcall stand-ins with PIN_FUNC instead of linking the lib in TUs that do not need CIL inlining (render_009 now has none of the lib). D3DDevice_SetVertexShaderConstant1 stand-in must be a leaf that copies 4 dwords and leaves EDX alone (the real one saves EBX, uses EAX/ECX only); an opaque g_fp() stand-in changes scheduling (clobbers EDX).
- Linking the real d3d8ltcg.lib also gives D3DDevice_Clear/Swap register conventions in the harness (0x3D690): provide stdcall stand-ins (harness/render/graphicsmgr.swap.cpp) -- they restored CreateTiledSurface 0x3D500 MATCH after OpenRenderWare was added (adding code to the TU had flipped it by changing whole-program inline thresholds).
- Constant-register choice (0 vs 1 in EBX) in OpenRenderWare is unresolved: the game picks 0 (6+ byte/dword uses before RwEngineInit plus compares), ours 1.

Split corrections
- none.

Merge items (shared headers; only additions / padding replaced by fields, offsets unchanged)
- include/render/graphicsmgr.h: declared `void OpenRenderWare();` (0x3D690, this in ESI); replaced _pad0[0x470] by fields m_width(+0) m_height(+4) m_bitsPerPixel(+8) m_widescreen(+0xD) m_pal50(+0xE) m_displayWidth(+0x3BC) m_displayHeight(+0x3C0) m_blurVS(+0x460) m_blurPS(+0x464) plus pads; replaced _pad868 by `D3DSurface *m_bootDepthStencil` (+0x868); appended pad + m_9a8,m_9ac,m_9b0,m_9b4,m_9b8 (+0x9A8..0x9B8) and CHANGED the CheckSize from 0x8F0 to 0x9BC (the object really extends past 0x8F0: 0x3D690 writes up to +0x9B8) plus an offset check for m_blurTextures.
- include/render/lightvolume.h: added decls ResetBlurPassStates() 0x39140, SetBlurPassStates() 0x39D60.
- include/render/water.h: added decl SetPlainTexturedPassStates() 0x41270.
- Globals to define in a data TU: g_4A1D10 (0x004A1D10, D3DResource *, released by 0x39140; maybe an array/struct member next to g_effectTarget 0x4A1D04) -- extern in src/render/render_009.cpp. g_pal50Hz / g_progressiveScan definitions were added to harness/render/graphicsmgr.drv.cpp.
- New harness files: harness/render/graphicsmgr.rw.nogl.cpp (RW + XGet* stubs), graphicsmgr.swap.cpp (Clear/Swap), render_009.rw.cpp, water.rw.cpp (each includes render/rw.standins.cpp), render_009.d3d.cpp rewritten (was a comment only) with SetStreamSource/Release/SetVertexShaderConstant1 stand-ins; render_009.drv.cpp no longer has the HARNESS-LINK line.

Proposed config/symbols.csv rows
0x00039140,ResetBlurPassStates,func,cdecl,confirmed,p257 harness MATCH,"RwXb deferred render/stage state defaults; SetStreamSource(0,NULL,0); releases g_4A1D10"
0x00039D60,SetBlurPassStates,func,cdecl,confirmed,p257 harness MATCH,"VS const 100, blur VS/PS from gm+0x460/0x464, RS 3B 3C 40 43 93, stage 0 reads blur texture 1"
0x00041270,SetPlainTexturedPassStates,func,cdecl,confirmed,p257 harness MATCH,"RS 8F 93 40 41, stage textures NULL, stage states 0/1 = 1 for stages 0-3"
0x0003D690,CGraphicsManager::OpenRenderWare,func,thiscall this=ESI,likely,p257 NONMATCHING,"RwEngineInit/Open/Start with a 0x28-byte video mode; PAL/HDTV detection; clears and swaps twice"
0x001DD310,RwEngineFunc_1DD310,func,cdecl,guess,p257,"one int arg (0), called between RwEngineInit and RwEngineOpen"
0x001ED200,RwEngineFunc_1ED200,func,cdecl,guess,p257,"no args, called before RwEngineOpen"
0x001DB150,RwEngineFunc_1DB150,func,cdecl,guess,p257,"takes pointer to {mode*} (video mode set-up), before RwEngineStart"
0x001DACF0,RwEngineStart,func,cdecl,guess,p257,"returns 0 on failure; failure path calls 0x1DADC0 then 0x1DAE20"
0x001DADC0,RwEngineFunc_1DADC0,func,cdecl,guess,p257,"failure path of 0x3D690 (RwEngineStop?)"
0x001DAE20,RwEngineFunc_1DAE20,func,cdecl,guess,p257,"failure path of 0x3D690 (RwEngineClose?)"
0x001CFF80,XGetAVPack,func,stdcall,likely,p257,"returns XC_AV_PACK_HDTV (1) tested together with video flag 8 (480p) in 0x3D690"
0x004A1D10,g_4A1D10,data,D3DResource*,guess,p257,"released and nulled by 0x39140"

Context pack gaps
- Pack did not name 0x1DD310/0x1ED200/0x1DB150/0x1DACF0/0x1DADC0/0x1DAE20 (RW engine open/start sequence) nor 0x1CFF80 (= XGetAVPack from its use).
- The struct matches for 0x3D690 did not warn that the header's CheckSize (0x8F0) was smaller than the offsets the function writes (+0x9B8).
- Pack said "d3d8ltcg real lib linked" nowhere for graphicsmgr's Clear/Swap callees; the real lib silently changes their convention to registers.
- The pack's globals list for the RW state queue (0x75D4A0/0x75DB80/0x75D740 bases) is in include/rw/rwcore.h; ctxpack could resolve 0x75Dxxx addresses to RS ids/stage types automatically (build/agent_p257_rend/dec.py does this).
- dirty-flag compare addresses (e.g. 0x75dc6c) were listed as "?" globals; mapping them to g_rwXbRenderStateDirty[id] would remove most manual work.
