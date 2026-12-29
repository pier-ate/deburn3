# Wave 3: render (assignment W3E_render)

One agent's results for `config/waves/wave3.json` → `W3E_render`. Flags were always
`/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`. The run was cut short by a session limit, so only the first
TUs of the list were done; the rest are listed as not attempted.

## Results

| Measure | Before | After |
|---|---|---|
| `progress.py render` (render/ rows) | 36/51 | **48/67** |
| regressions | | **0** (every pre-existing row unchanged or better) |

| TU | Matched | Notes |
|---|---|---|
| `eatrax` (new) | 2/5 | `0x2DE40` InitEATraxSprite, `0x2EA40` CB3EATraxDisplay::Update match. `0x2DF00` DrawEATrax, `0x2E7A0` DrawFontText, `0x2EB50` CB3EATraxDisplay::Render NONMATCHING (see below) |
| `sparks` (new) | 8/10 | scrape trails ("fxscrape"), a copy of skids. `0x44FE0` Reset and `0x450E0` CScrape::AddPoint NONMATCHING. `0x453F0` DrawScrapes (0x4C5 bytes) not attempted (driver stand-in) |
| `render/glowsprites` (new) | 1/1 | `0x42B00` CGlowPool::Add. `0x42BC0` (draw, 0x460 bytes) not attempted |
| `skids` (wave 2) | 7/10 (was 6) | `0x3B180` CSkidMgr::Update now matches (rule 2 below) |
| `render/zoomblur`, `render_010`, `graphicsmgr`, `render/trackmesh`, `render_007`, `C_vt_003AB368` | — | not attempted (session limit) |
| wave-2 large functions `0x32020`, `0x32580`, `0x38200`, `0x3C390`, `0x44170` | — | not attempted |

Files: `src/render/{eatrax,sparks,glowsprites}.cpp`, `include/render/{eatrax,sparks,glowpool}.h`,
`harness/render/{eatrax,sparks,glowsprites}.*.cpp`, and a shared `harness/render/twod.standins.cpp`
(the 2D library's Draw2DRects/PackColour/Flush2D stand-ins, copied from render/hudbar's driver, plus
the 2D scratch arrays `g_2dCorners`/`g_2dUVs`).

### NONMATCHING details

- `0x2EB50` CB3EATraxDisplay::Render: identical except our build realigns the stack (`and esp,-8`) for the
  `CVec2` temporary (`root->size = CVec2(...)`); the game has a plain EBP frame. Tried: `double`/
  `__m64`/`__int64` unions, a plain struct, dead asm, an aligned caller. Note that `DrawFontText`
  (stack arguments, CVec2 locals) gets the plain EBP frame in our build too.
- `0x2E7A0` DrawFontText: 4 instructions; the operand order of `size.x*offset.x` and `uvSize.x+uv.x`
  (the other operand is loaded first). ~15 shapes.
- `0x2DF00` DrawEATrax: the game writes each rectangle through a copied pointer (`mov ecx,esi`)
  and schedules the UV/corner stores differently; the curve and guard-static parts match.
- `0x44FE0` CScrape::Reset: our build keeps 0 in EDX for the five zero stores and then needs ESI
  for the CRandom step; the game stores immediates.
- `0x450E0` CScrape::AddPoint: the game copies `pos` into a second local before lifting it and
  passes TransformPoint a fresh copy.

## Matching rules learned

1. **A function-local `static float s = kConst;` (kConst a `const float`) is a guarded dynamic
   initialiser** whose stored value is the folded literal: `mov eax,[guard]; test al,1; jne;
   movss xmm,[literal]; or eax,1; ...`, the guard dword kept in EAX across consecutive statics. A
   literal initialiser (`static float s = 3.618f;`) is static-initialised instead (no guard), and
   `static float b = 1.0f - a;` gets a byte-tested guard. Scratch: `build/agent_w3e/scratch/st.cpp`
   (an inline identity function call behaves like the const). Evidence: 0x2DF00 (guard 0x754C44).
2. **Index the list instead of walking a pointer in remove-while-iterating loops.**
   `for (i = 0; i < lists[t].count; i++) { CSkid *s = lists[t].skids[i]; ... RemoveAt(i); i--; }`
   matched both `0x44D70` and the wave-2 skids `0x3B180` (20 pointer shapes had failed); the loop
   bound must be read through `lists[t]`, not a reference local.
3. **Re-reads after vector stores mean separate statements.** `list->points[list->count - 1] =
   ...` (count re-read, no local) matched `0x45050`; an inline `CScrapeList::Add(const CSkidPoint&)`
   doing `points[count].pos = ..; points[count].side = ..; count++` matched the re-read in 0x44EF0.
4. **Arguments of an inline set-up helper are built right to left.** `0x2DE40` builds the colour,
   then the size, then the position temporaries; that is `spr->Set(pos, size, colour)` with a
   `CVec4` filled field by field (`_mm_setr_ps` gets sunk to its use).
5. **Pin address-taken globals (recipe item 7) again:** `g_hudTextures` had to be address-taken in
   the driver before `mov esi,[g_hudTextures]` stayed after the callback store (0x2DE40).
6. **A callee's convention did change with its caller's body** (contradicting ltcg-conventions R7):
   `CScrapeMgr::Alloc` (type in EBX, matching) moved `type` to the stack, `ret 4`, when only its
   caller 0x44EF0's copy statement was rewritten. Keep an eye on already-matching callees when
   editing callers.
7. **Statement order of two stores can decide the match** even when the scheduler reorders
   (`s->time = ...; s->flags |= ...` vs the reverse in 0x44EF0), and an inline `Init(items, max)`
   helper fixed the `lea` scheduling of the scrape free list in the constructor 0x44BF0.
8. **`0x35BF1C` (64.0f) is just the pooled `__real@42800000`** literal shared with d3d8ltcg.lib,
   not a D3D variable: 0x2DE40 (sprite height) and 0x42B00 use it as a plain `64.0f`. wave1's
   `g_d3dMaxPointSize` name for it is probably wrong (render/sparkpool still declares it).

## Proposed `config/symbols.csv` rows

```
0x0002DE40,InitEATraxSprite,func,"spr=edi",matched,src/render/eatrax.cpp,
0x0002DF00,DrawEATrax,func,cdecl,guess,src/render/eatrax.cpp,"sprite draw callback; NONMATCHING"
0x0002E7A0,DrawFontText,func,"scale=eax font=edi colour,pos,text,maxWidth=stack",guess,src/render/eatrax.cpp,NONMATCHING
0x0002EA40,CB3EATraxDisplay::Update,func,"this=ecx",matched,src/render/eatrax.cpp,
0x0002EB50,CB3EATraxDisplay::Render,func,"this=esi",guess,src/render/eatrax.cpp,"NONMATCHING; split: belongs to eatrax"
0x0045BAD0,g_eaTraxDisplay,data,"CB3EATraxDisplay (2D sprite view + panel state)",likely,disasm,
0x004D6180,g_font,data,"CFont* (g_graphicsManager+0x10)",likely,disasm,
0x0049FAD0,g_2dCorners,data,"CVec2[508] 2D scratch",likely,disasm,"167 refs"
0x004A0AB0,g_2dUVs,data,"CVec2[508] 2D scratch",likely,disasm,
0x001C67D0,CSpriteView::Render,func,"this=ecx first=eax count=stack ret 4",likely,disasm,
0x00044BF0,CScrapeMgr::CScrapeMgr,func,"this=eax",matched,src/render/scrapes.cpp,
0x00044CF0,CScrapeMgr::Init,func,"this=edx ret al",matched,src/render/scrapes.cpp,
0x00044D70,CScrapeMgr::Update,func,"this=ebx",matched,src/render/scrapes.cpp,
0x00044E10,CScrapeMgr::Alloc,func,"this=esi type=ebx",matched,src/render/scrapes.cpp,
0x00044E70,CScrapeMgr::Render,func,"this=ebx",matched,src/render/scrapes.cpp,
0x00044EF0,CScrapeEmitter::AddPoint,func,"this=edi mgr=edx 4 stack ret 0x10",matched,src/render/scrapes.cpp,
0x00044FE0,CScrape::Reset,func,"this=eax type=ecx",guess,src/render/scrapes.cpp,NONMATCHING
0x00045050,CScrape::Update,func,"this=eax",matched,src/render/scrapes.cpp,
0x000450E0,CScrape::AddPoint,func,"this=esi pos=eax mat=ecx normal=stack ret 4",guess,src/render/scrapes.cpp,NONMATCHING
0x00045310,EndScrapes,func,,matched,src/render/scrapes.cpp,
0x000453F0,DrawScrapes,func,"count=edx list,type=stack",likely,disasm,
0x0054F1A0,g_scrapeTypes,data,"CScrapeType[1] (0x40)",likely,disasm,
0x00460768,g_scrapeRandom,data,CRandom,likely,disasm,
0x00042B00,CGlowPool::Add,func,"this=ecx pos=edx 4 stack ret 0x10",matched,src/render/glowsprites.cpp,
0x00042BC0,DrawGlowPool,func,"cdecl (pool, texture)",likely,disasm,
```

## Split corrections

- **eatrax ends at 0x2EBDA, not 0x2EB50:** `0x2EB50` (CB3EATraxDisplay::Render, calls Update 0x2EA40 and
  uses the panel sprite) belongs to eatrax; radialblur starts after it. It is annotated in
  `src/render/eatrax.cpp`.
- `render_017` (0x42EC0) remains a loop inside 0x42BC0 (as wave 1 said).

## Merge items

- `CSpriteView` (include/render/eatrax.h) is the cg1 2D library's sprite view; `hud/hudwidget.h`'s
  `CHudView` is the same object (pools +0x2C, count +0x30). One class in `include/cg1`.
- `g_2dCorners`/`g_2dUVs` belong in `include/cg1/twod.h`.
- `CHudSprite` (hud/hudwidget.h) types +0x20 as `float u`; for the EA Trax sprite it is a texture
  pointer followed by user data (`CEATraxInfo`). The node's user area is per-callback.
- `g_timeNow` is declared `volatile` in `game/input.h`; eatrax includes that header for it.
- `include/core/vec4.h`: no change needed, but there is no float constructor; colour constants are
  built field by field (rule 4).

## Friction

- The session limit cut the run after three TUs; six TUs and the wave-2 large functions remain.
- `variants.py` derives the symbol from the first definition after the annotation, so a variant that
  starts with a helper struct fails ("symbol not found"); give the annotation an explicit symbol.
- Helper scripts in `build/agent_w3e/`: `run.sh <tu>` (harness with all of the TU's stand-ins),
  `fn.py <out> <va>` (one function's diff from `--show` output) and `mkvar.py <tu> <va> <spec.py>`
  (variants as search/replace lists over the current function text). `mkvar.py` was the most useful
  and is worth promoting next to `tools/variants.py`.

## Continuation (agent E2)

Second pass over the W3E_render list, same flags. `progress.py render`: **48/67 → 64/94** matched,
0 regressions (every previously listed row identical; `hud` re-run after the `hudwidget.h` edit:
unchanged, no build errors).

| TU | Matched | Notes |
|---|---|---|
| `render/zoomblur` (new) | 1/1 | `0x45EE0` SetScreenBlurStates. `0x461C0` (0x130D) and `0x474D0` (0xBBF), the two full-screen blur passes, not attempted |
| `graphicsmgr` (new) | 3/3 | `0x3D4A0` GetFormatBitsPerPixel, `0x3D620` CreateSurface, `0x3D500` CreateTiledSurface. `0x3C8A0` Construct, `0x3CA90`, `0x3D690` OpenRenderWare, `0x3D890` not attempted |
| `render/streaks` (new) | 7/11 | trail/streak render states `0x35D00` `0x35EA0` `0x35F40` `0x36070`, `0x36220` CPlayerFlow::TestFlag, `0x363C0` CTrailPool::Clear, `0x36450` CTrail::Init. NONMATCHING: `0x340E0` (Lerp copy), `0x35C00`, `0x36250`, `0x365D0`. Not attempted: `0x34130`, `0x35740`, `0x35A80`, `0x367C0`, `0x380D0` |
| `render/trackmesh` (new) | 1/2 | `0x38C60` CLightVolume::SetBox. `0x3A740` Setup NONMATCHING. The rest (`0x38D10`, `0x39140`, `0x393C0`, `0x39D60`, `0x39F60`, `0x3A3C0`) not attempted |
| `C_vt_003AB368` (new) | 4/10 | `0x48680` SinCosVec, `0x486E0` SinCosVec2, `0x4BF10` CBoostFlames::Reset, `0x4D830` CB3HUDBoostBar::UpdateTransition. NONMATCHING: `0x487A0`, `0x48800`, `0x4B1C0`, `0x4D800`, `0x4D8B0`, `0x4D940`. 17 more not attempted |
| `render_010` | — | not attempted (both functions are heavy on D3D vertex-shader constants) |
| large `0x32020`, `0x32580`, `0x38200`, `0x3C390`, `0x44170`, DrawScrapes `0x453F0`, DrawGlowPool `0x42BC0` | — | not attempted |
| near-misses | — | sparks `0x44FE0`: three CRandom::Int spellings (`>>` on int, `(short)` of the unsigned shift, separate statements) give the same 25-line diff, so the scheduling of the zero stores is the problem, not the random step. The eatrax near-misses were not retried |

Files: `src/render/{zoomblur,graphicsmgr,render_007,trackmesh,C_vt_003AB368}.cpp`; new headers
`include/render/{trails,lightvolume,boostwidget}.h`; fields added to `include/render/graphicsmgr.h`;
drivers and stand-ins `harness/render/{zoomblur,graphicsmgr,render_007,trackmesh,C_vt_003AB368}.*.cpp`
(`graphicsmgr.xg.cpp` holds XPhysicalAlloc, the xgraphics header encoder 0x360A7F and an inline
XGSetSurfaceHeader). `harness/render/d3d.standins.cpp` gained the device tile array (+0x1AC0), the
Z-tag allocator (+0x1C28), `D3D_FreeTileTags` (0x3568C5, index in EBX), `D3D_SetTileNoWait`
(0x34E0E0) and an inline `D3DDevice_SetTile`. Helper scripts are in `build/agent_e2/`: copies of the
W3E `run.sh`/`fn.py`/`mkvar.py`, plus `rs.py`, which names D3DRS values from the XDK header.

### NONMATCHING details

- `0x340E0` Lerp is the out-of-line copy of `core/vec4.h`'s Lerp. The first module that doesn't
  inline it is the streak draw 0x34130. The copy has a and b on the stack and loads them straight
  into ESI/EDI. The header's pointer-local form (`pa`/`pb`, chosen for the HUD's inlined uses)
  spills them. With `mov esi, a` / `mov edi, b` naming the reference parameters, the copy
  **matches** (`build/agent_e2/scratch/lerp.cpp`). The header owner needs to reconcile the inlined
  and out-of-line shapes.
- `0x35C00` CStreak::AddSegment differs only in convention. The game has this=EAX, pos=EDX and
  colour on the stack (9 stack args, `ret 0x24`). The build gives this=ECX, pos=EAX, colour=EDX.
  CONV_STACK_ASM on colour moves colour but not the other two. Putting pos last moves `second` into
  AL instead.
- `0x36250` CTrailPool::Init: the game sums `life[3]+life[1]+life[0]+life[2]` whatever order the
  source uses (24 permutations and three bracketings tried). It loads `life` before the multiply
  for rings 0, 1 and 3 but not for ring 2. Swapping the `scale*life` operands changes nothing. A
  loop is not unrolled.
- `0x365D0` CTrail::AddPoint differs in register allocation. The game keeps `this` on the stack
  (reloaded for each `def` access), `big` in AL, `height` in **XMM5** and pos/vel on the stack. Ours
  has pos/vel in EAX/EDI and height in XMM4. The bounce arithmetic (constants 2, -1 and 0.5, `Sqrt`
  from maths.h) is believed right.
- `0x3A740` CLightVolume::Setup has two differences:
  - CMatrix::Rotation's out-of-line convention. The game pushes the return slot and passes the axis
    in EAX. The harness passes the slot in EAX and the axis in ECX. This is the known core/vec4.cpp
    NONMATCHING of 0x11900.
  - `rotate` arrives in DL instead of BL.
- `0x487A0` CHudView::MoveSprite: `spr` arrives on the stack instead of in EAX. The from/to
  registers and the body line up once the declaration order is (spr, from, to). `0x4D8B0` and
  `0x4D940` follow its convention.
- `0x4D800` CB3HUDBoostBar::Update: the game has an `and esp,-8` frame with no visible local.
- `0x48800` CBoostSprite::InitFlame: 3 lines differ; the pos.x store is scheduled one slot later.
- `0x4B1C0` CBoostSprite::InitGlow: `this` arrives on the stack (in EAX in the game), whether it's
  written as a member or a free function. The body is otherwise identical.

### Matching rules learned

1. **`return x != 0;` on a 64-bit mask gives the branchy `mov eax,1 / xor eax,eax` bool**, even when
   every caller tests AL (0x36220). `if (x) return true; return false;`, the ternary and an int
   return all give `mov al,1 / xor al,al`.
2. **Use one shared zero for several vector locals.** Declare `__m128 zero = _mm_setzero_ps();`
   before an unrelated store, then `CVec4 a(zero), b(zero)`. That puts the `xorps` ahead of the
   store and the zero stores after it (0x38C60). One `_mm_setzero_ps()` per constructor, or a chained
   assignment, did not.
3. **Building a CVec4 from four floats of an unaligned table**: a helper that takes four floats and
   assigns x, y, z, w gives the game's movss-to-stack then movaps copy (0x36450). `_mm_setr_ps`
   reverses the order, and a `const float *` helper materialises the row pointer.
4. **Inline library functions cross TUs from a stand-in file when that file takes their address.**
   `__forceinline DWORD WINAPI XGSetSurfaceHeader(...)` plus `PIN_FUNC(XGSetSurfaceHeader)` in
   `graphicsmgr.xg.cpp` is inlined into src code. The plain __forceinline definition was not
   emitted and the link failed. The inlined body's store order then has to suit every site: Common,
   Lock, Data, Parent matched both 0x3D500 and 0x3D620.
5. **A stand-in's internal shape can decide a caller's homes.** In 0x3D500 the surface pointer moved
   from the stack to EDI (as in the game) only when the inlined `SetTile(NULL)` cleared the tile
   with `memset` instead of six field stores.
6. **To home a stand-in parameter in EBX**, create two longer-lived locals first (they take ESI and
   EDI) and use the parameter twice after an opaque call (D3D_FreeTileTags).
7. **Scratch registers for reference parameters came out in reverse declaration order** in three
   cases. In 0x48800 and 0x4B1C0 the game's ECX/EDX pair came out swapped until the declaration
   order of pos/pivot was swapped. The two pool indices of 0x487A0 did the same. Try this early when
   two pointer parameters land in each other's register.
8. **`switch` case blocks are laid out in source order**, whatever the jump table's index order.
   0x3D4A0's table lists the 16-bit formats first, but the 32-bit `case` group comes first in the
   code, so it was written first.
9. **State-cache helpers inline cleanly from `rw/rwcore.h`.** SetScreenBlurStates, the four trail
   state functions and the tail-merged `switch` of 0x35D00 all matched on the first try with
   RwXbSetRenderState/RwXbSetStageState and the XDK enum names (`build/agent_e2/rs.py` names the
   D3DRS values).

### Split corrections

- `render/streaks` (0x340E0-0x38200) holds several things:
  - the Lerp copy;
  - light-streak ribbons (0x34130, 0x35740, 0x35A80, 0x35C00-0x36070);
  - `CPlayerFlow::TestFlag` (0x36220). It is called only from 0x45E6C and the race-flow code
    (0x168416-0x17A042), so its home file is unknown;
  - particle trails (0x36250-0x367C0);
  - the trail-memory sizing loop 0x380D0.
- `render/trackmesh` and `render_010` share one object, the projected-light volume at 0x549E50
  (`include/render/instancedmesh.h`). They may be one file.
- `C_vt_003AB368` starts with three maths helpers (0x48680, 0x486E0, CRandom::Float 0x48760) and
  0x487A0 (a 2D-library pool helper), then the boost-bar widget. The widget code
  (0x488A0-0x4D990) belongs with the HUD. `0x4D990` CUVRect::CUVRect belongs to the widget TU too.

### Header notes for other owners

- `include/core/vec4.h` Lerp: see the NONMATCHING note above. Asm that names the parameters directly
  matches the out-of-line copy.
- `include/hud/hudwidget.h`:
  - added `CHudView::MoveSprite` (declaration only);
  - `CHudSprite +0x20` holds the draw-context pointer for the boost sprites, but `u` is declared
    float;
  - **`CUVRect` is 0x20 bytes, not 0x10.** 0x4D990 writes four UV corners
    (u0,v0),(u1,v1),(u1,v0),(u0,v1). Its third argument is a size (uv1 = uv0 + size/tex), not the
    bottom-right corner;
  - the pool records keep the sprite list head at +0x08 (`CHudPoolRec::pad04[1]`).
- `include/race/playerflow.h`: added `bool CPlayerFlow::TestFlag(int bit) const` (0x36220).
- `include/score/boostbar.h` already has a `CBoostFlame` with an unrelated layout. The widget's
  particle type is named `CBoostFlameParticle` in `render/boostwidget.h` to avoid the clash.
- `include/render/graphicsmgr.h`: CGraphicsManager +0x470..+0x480 are shader handles (shape-particle
  VS, two blur PSs, trail VS/PS). render/shapeparticles still declares 0x4D65E0 as a separate global,
  `g_shapeParticleVS`, at the same address as `m_shapeParticleVS`.

### Proposed `config/symbols.csv` rows

```
0x00045EE0,SetScreenBlurStates,func,cdecl,matched,src/render/zoomblur.cpp,
0x000461C0,DrawScreenBlur,func,"params=eax",guess,disasm,"first full-screen blur pass (0x1AE68E)"
0x000474D0,DrawScreenBlur2,func,"params=edi",guess,disasm,"second blur pass (0x1AE693)"
0x0003D4A0,GetFormatBitsPerPixel,func,"format=eax",matched,src/render/graphicsmgr.cpp,
0x0003D500,CreateTiledSurface,func,"tile=eax surface=edi 3 stack",matched,src/render/graphicsmgr.cpp,
0x0003D620,CreateSurface,func,"surface=edi 3 stack",matched,src/render/graphicsmgr.cpp,
0x00035C00,CStreak::AddSegment,func,"this=eax pos=edx 9 stack ret 0x24",guess,src/render/streaks.cpp,NONMATCHING
0x00035D00,SetTrailBlend,func,"style=eax",matched,src/render/streaks.cpp,
0x00035EA0,ResetTrailBlend,func,"style=eax",matched,src/render/streaks.cpp,
0x00035F40,BeginTrails,func,cdecl,matched,src/render/streaks.cpp,
0x00036070,EndTrails,func,,matched,src/render/streaks.cpp,
0x00036220,CPlayerFlow::TestFlag,func,"this=esi bit=ecx",matched,src/render/streaks.cpp,
0x00036250,CTrailPool::Init,func,"this=stack big=al def=ecx ret 4",guess,src/render/streaks.cpp,NONMATCHING
0x000363C0,CTrailPool::Clear,func,"this=stack ret 4",matched,src/render/streaks.cpp,
0x00036450,CTrail::Init,func,"this=esi type=eax",matched,src/render/streaks.cpp,
0x000365D0,CTrail::AddPoint,func,"this=stack big=al height=xmm5 3 stack ret 0x10",guess,src/render/streaks.cpp,NONMATCHING
0x00038C60,CLightVolume::SetBox,func,"this=eax box=ecx",matched,src/render/trackmesh.cpp,
0x000393C0,CLightVolume::SetType,func,"this=eax type=esi",likely,disasm,
0x0003A740,CLightVolume::Setup,func,"this=edi vb=eax mode=ecx rotate=bl 5 stack ret 0x14",guess,src/render/trackmesh.cpp,NONMATCHING
0x00048680,SinCosVec,func,"ret=eax angle=stack",matched,src/render/hudboostbar.cpp,
0x000486E0,SinCosVec2,func,"ret=eax a,b=stack",matched,src/render/hudboostbar.cpp,
0x000487A0,CHudView::MoveSprite,func,"this=stack spr=eax to=ecx from=edx ret 4",guess,src/render/hudboostbar.cpp,NONMATCHING
0x00048800,CBoostSprite::InitFlame,func,"this=stack pos=edx pivot=ecx ret 0xc",guess,src/render/hudboostbar.cpp,NONMATCHING
0x0004AE40,DrawBoostFlames,func,cdecl,likely,disasm,"sprite draw callback"
0x0004B1C0,CBoostSprite::InitGlow,func,"this=eax pos=edx pivot=ecx flames=esi",guess,src/render/hudboostbar.cpp,NONMATCHING
0x0004B4D0,DrawBoostGlow,func,cdecl,likely,disasm,"sprite draw callback"
0x0004BF10,CBoostFlames::Reset,func,"this=eax",matched,src/render/hudboostbar.cpp,
0x0004BFC0,CB3HUDBoostBar::Init,func,,likely,disasm,"12 callers in hud/hudmanager"
0x0004C390,CB3HUDBoostBar::Animate,func,"this=esi dt=stack ret 4",likely,disasm,
0x0004D310,CB3HUDBoostBar::MessagesUpdate,func,"this=eax dt=stack ret 4",likely,disasm,
0x0004D800,CB3HUDBoostBar::Update,func,thiscall,guess,src/render/hudboostbar.cpp,NONMATCHING
0x0004D830,CB3HUDBoostBar::UpdateTransition,func,thiscall,matched,src/render/hudboostbar.cpp,
0x0004D8B0,CB3HUDBoostBar::AttachToPartner,func,"this=esi",guess,src/render/hudboostbar.cpp,NONMATCHING
0x0004D940,CB3HUDBoostBar::AttachToSelf,func,"this=esi",guess,src/render/hudboostbar.cpp,NONMATCHING
0x003568C5,D3D_FreeTileTags,func,"index=ebx 2 stack ret 8",likely,disasm,"d3d8ltcg.lib internal (name descriptive)"
0x0034E0E0,D3D_SetTileNoWait,func,"index=eax tile=ecx",likely,disasm,"d3d8ltcg.lib internal"
0x00360A7F,XGEncodeResourceHeader,func,"cube=al height=ecx 8 stack ret 0x20",likely,disasm,"xgraphics/d3d lib internal (name descriptive)"
0x004D65E4,g_graphicsManager.m_screenBlurPS,data,DWORD,likely,disasm,
0x004D65E8,g_graphicsManager.m_screenBlurPS2,data,DWORD,likely,disasm,
0x004D65EC,g_graphicsManager.m_trailVS,data,DWORD,likely,disasm,
0x004D65F0,g_graphicsManager.m_trailPS,data,DWORD,likely,disasm,
0x0045D190,g_trailsPassB,data,bool,likely,disasm,
0x0045D191,g_trailsPassA,data,bool,likely,disasm,
0x00418EA0,g_trailDefs,data,"CTrailDef[] stride 0x7C",likely,disasm,
0x0047A270,g_trailMemory,data,"char[] trail point groups",likely,disasm,
0x003F7318,g_trailMemoryUsed,data,"int (starts at -1)",likely,disasm,
0x00549E50,g_lightVolume,data,CLightVolume,likely,disasm,
0x003FD550,g_boostBarWidgets,data,"CB3HUDBoostBar[2] (0x3FD550, 0x3FE6A0)",guess,config/vtables.csv,
0x003FCAA0,g_boostFlameSize,data,"CVec2 (360,28)",likely,disasm,
0x003FCBE0,g_boostGlowSize,data,"CVec2 (210,26)",likely,disasm,
```
