Batch p315_rend report
Result: 0 matched / 2 attempted (both NONMATCHING, near-miss) / 4 assigned. No regressions (progress render_009 3/5 [was 3/4], render_006 3/6 [was 3/5]; same matched set).

va | size | status | attempts | note
0x000488a0 | 0x356 | not-attempted | 0 | DrawBoostFlames helper (esi=spr, ecx=count, xmm2=t, stack float). Two Draw2DRects calls (second guarded by stack float > 0), CVec2-operator spill traffic everywhere (movss/mov via [esp+0..0xc]); out of tool budget before decoding it.
0x00049ad0 | 0x361 | not-attempted | 0 | DrawBoostFlames helper #2 (edi=ring/pool, two stack floats); Flush2D/SetPalette/Draw2DRects/Draw2DColouredVerts callees; out of tool budget.
0x00032dc0 | 0x370 | NONMATCHING | 6 | SetupFlareA(a=EAX->ESI, p=EDI, height, size stack). Prologue, convention, TransformDirection out-of-line (via /d2 -inlT56 -inlfcsw20 in drv), flare/else branch head match; left: r.z in XMM4 (game XMM3), game keeps a*128 in XMM4 and stores the globals later, frame 0x5c vs 0x4c (one extra 16-byte slot).
0x0003a3c0 | 0x37c (code 0x35a + 0x20 jump table) | NONMATCHING | 7 | CLightVolume::SetTypeB. Whole body structurally matches (switch 4,10,3,6,default, frame, OOL calls, constants); left: stage-state 0xB block has dirty flag in EDX/value in ECX (game ECX/EDX), 0x93 default loaded into EDX (game EAX), `mov ecx,0x63` after `lea edx` (game before).

New matching rules
- Locals that only get stored per element (c.x=..; no vector op) but sit at 16-aligned slots in an `and esp,-16` frame are CVec4 (not float[4]); using CVec4 for the PSC/VSC constant blocks produced the game's frame (SetTypeB). A CVec4 declared uninitialised at function top then assigned from memory gives movaps; declare/copy-construct inside the arm (`CVec4 col = *(const CVec4*)p;` = 4 integer moves).
- Harness stand-in for RwXbSetRenderStateOOL (state=EAX, value=EDX) that keeps the game's `mov edx,K` before every call: noinline body `g_sink = state; FastSink(0, value);` with an address-taken `__fastcall FastSink(int,unsigned)` (opaque), see harness/render/render_009.drv.cpp. A body that merely preserves EDX (the real one) makes LTCG drop the repeated `mov edx,ebx`; an `xor value` made value land in ECX.
- `CVec4 r; r = TransformDirection(..)` (out-of-line, ret slot in EAX) gives the game's `movaps xmm0,[eax]; movaps [r],xmm0` copy; `CVec4 r = TransformDirection(..)` reads the slot directly (0x32dc0).
- TransformDirection out-of-line in a big function: `// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"` in harness/render/render_006.drv.cpp keeps Vec4 ops inline and outlines it; earlier matched functions in render_006 unaffected.
- floor() in the game is the CRT 0x243743 (non-LTCG, double on stack): stand-in in a .nogl.cpp (harness/render/render_009.floor.nogl.cpp); `1.0f - (x - floor(x))` compiles to the game's x87 chain (fld/fstp qword, call, fsubr, fsubr, fstp).

Split corrections
- None. Note 0x3A3C0's batch size 0x37c includes the 8-entry jump table (0x3a71c-0x3a73c); code ends 0x3a719.

Merge items (include/ additions only)
- include/render/flare.h: added `void SetupFlareA(const CVec4 *a, const CVec4 *p, float height, float size);  // 0x32DC0` before #endif.
- Globals added as externs inside src/render/render_006.cpp (defined in harness/render/render_006.drv.cpp only; datadefs should own them in the final link): g_flareBehind 0x45D168 (bool), g_flareSizeX 0x45D16C, g_flareWidth 0x45D12C (int), g_flareHeight 0x45D130 (int), g_flareSizeY 0x45D134, g_flareAspect 0x45D178, g_flareInvFov 0x45D17C, g_flareScreenW 0x4D9200, g_flareScreenH 0x4D9204, g_flareSunA 0x4D9220 (CVec4), g_flareSunB 0x4D9300 (CVec4), g_flareProjX 0x4D9408, g_flareProjY 0x4D940C.
- src/render/render_009.cpp now includes cg1/twod.h, world/environment.h, game/gameobj.h, math.h and declares `extern DWORD g_rsDefault93; // 0x4D6B34` (defined in harness/render/render_009.drv.cpp; datadefs should place it).
- New harness files: harness/render/render_009.floor.nogl.cpp (floor stand-in); render_009.drv.cpp now defines g_rsDefault93, g_2dBoundTexture, g_environment, RwXbSetRenderStateOOL, D3DDevice_SetPixelShaderConstant stand-ins (LTCG, count=EAX reg=ECX, ALIGN_NEED) and calls SetTypeB (this=EAX, type=ESI); render_006.drv.cpp defines the flare globals above and calls SetupFlareA.

Proposed symbols.csv rows (addresses not already present, check before adding)
0x00032DC0,SetupFlareA,func,a=eax->esi p=edi height size stack caller-pop,likely,decomp p315_rend,sun flare set-up before FlushFlareA
0x0045D168,g_flareBehind,data,bool,low,decomp p315_rend,
0x0045D16C,g_flareSizeX,data,float,low,decomp p315_rend,
0x0045D130,g_flareHeight,data,int,low,decomp p315_rend,
0x0045D134,g_flareSizeY,data,float,low,decomp p315_rend,
0x0045D178,g_flareAspect,data,float,low,decomp p315_rend,
0x0045D17C,g_flareInvFov,data,float,low,decomp p315_rend,
0x004D9200,g_flareScreenW,data,float,low,decomp p315_rend,
0x004D9204,g_flareScreenH,data,float,low,decomp p315_rend,
0x004D9220,g_flareSunA,data,CVec4,low,decomp p315_rend,
0x004D9300,g_flareSunB,data,CVec4,low,decomp p315_rend,
0x004D9408,g_flareProjX,data,float,low,decomp p315_rend,
0x004D940C,g_flareProjY,data,float,low,decomp p315_rend,
0x004D6B34,g_rsDefault93,data,DWORD,low,decomp p315_rend,default value of render state 0x93

Context pack gaps
- 0x32dc0: pack did not say the TransformDirection call needs the inliner threshold trick; found via RULES. Its callee note says inline_depth(0) which would also stop Vec4 inlining.
- 0x3a3c0: pack's globals list does not name 0x4d6b34 (outside g_graphicsManager, size 0x9BC) or the RwXb queue slots (rs 0x43/0x40/0x97/0x3B/0x93, stage 0 type 0xB); I derived them from rwcore.h addresses.
- Pack lists size 0x37c for 0x3a3c0 but its own text says 0x35a (table included in the former).
