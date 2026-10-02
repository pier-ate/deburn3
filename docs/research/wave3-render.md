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
| `eatrax` (new) | 2/5 | `0x2DE40` InitEATraxSprite, `0x2EA40` CEATrax::Update match. `0x2DF00` DrawEATrax, `0x2E7A0` DrawFontText, `0x2EB50` CEATrax::Render NONMATCHING (see below) |
| `sparks` (new) | 8/10 | scrape trails ("fxscrape"), a copy of skids. `0x44FE0` Reset and `0x450E0` CScrape::AddPoint NONMATCHING. `0x453F0` DrawScrapes (0x4C5 bytes) not attempted (driver stand-in) |
| `render_016` (new) | 1/1 | `0x42B00` CGlowPool::Add. `0x42BC0` (draw, 0x460 bytes) not attempted |
| `skids` (wave 2) | 7/10 (was 6) | `0x3B180` CSkidMgr::Update now matches (rule 2 below) |
| `render_023`, `render_010`, `graphicsmgr`, `render_009`, `render_007`, `C_vt_003AB368` | — | not attempted (session limit) |
| wave-2 large functions `0x32020`, `0x32580`, `0x38200`, `0x3C390`, `0x44170` | — | not attempted |

Files: `src/render/{eatrax,sparks,render_016}.cpp`, `include/render/{eatrax,sparks,glowpool}.h`,
`harness/render/{eatrax,sparks,render_016}.*.cpp`, and a shared `harness/render/twod.standins.cpp`
(the 2D library's Draw2DRects/PackColour/Flush2D stand-ins, copied from render_026's driver, plus
the 2D scratch arrays `g_2dCorners`/`g_2dUVs`).

### NONMATCHING details

- `0x2EB50` CEATrax::Render: identical except our build realigns the stack (`and esp,-8`) for the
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
   `g_d3dMaxPointSize` name for it is probably wrong (render_020 still declares it).

## Proposed `config/symbols.csv` rows

```
0x0002DE40,InitEATraxSprite,func,"spr=edi",matched,src/render/eatrax.cpp,
0x0002DF00,DrawEATrax,func,cdecl,guess,src/render/eatrax.cpp,"sprite draw callback; NONMATCHING"
0x0002E7A0,DrawFontText,func,"scale=eax font=edi colour,pos,text,maxWidth=stack",guess,src/render/eatrax.cpp,NONMATCHING
0x0002EA40,CEATrax::Update,func,"this=ecx",matched,src/render/eatrax.cpp,
0x0002EB50,CEATrax::Render,func,"this=esi",guess,src/render/eatrax.cpp,"NONMATCHING; split: belongs to eatrax"
0x0045BAD0,g_eaTrax,data,"CEATrax (2D sprite view + panel state)",likely,disasm,
0x004D6180,g_font,data,"CFont* (g_graphicsManager+0x10)",likely,disasm,
0x0049FAD0,g_2dCorners,data,"CVec2[508] 2D scratch",likely,disasm,"167 refs"
0x004A0AB0,g_2dUVs,data,"CVec2[508] 2D scratch",likely,disasm,
0x001C67D0,CSpriteView::Render,func,"this=ecx first=eax count=stack ret 4",likely,disasm,
0x00044BF0,CScrapeMgr::CScrapeMgr,func,"this=eax",matched,src/render/sparks.cpp,
0x00044CF0,CScrapeMgr::Init,func,"this=edx ret al",matched,src/render/sparks.cpp,
0x00044D70,CScrapeMgr::Update,func,"this=ebx",matched,src/render/sparks.cpp,
0x00044E10,CScrapeMgr::Alloc,func,"this=esi type=ebx",matched,src/render/sparks.cpp,
0x00044E70,CScrapeMgr::Render,func,"this=ebx",matched,src/render/sparks.cpp,
0x00044EF0,CScrapeEmitter::AddPoint,func,"this=edi mgr=edx 4 stack ret 0x10",matched,src/render/sparks.cpp,
0x00044FE0,CScrape::Reset,func,"this=eax type=ecx",guess,src/render/sparks.cpp,NONMATCHING
0x00045050,CScrape::Update,func,"this=eax",matched,src/render/sparks.cpp,
0x000450E0,CScrape::AddPoint,func,"this=esi pos=eax mat=ecx normal=stack ret 4",guess,src/render/sparks.cpp,NONMATCHING
0x00045310,EndScrapes,func,,matched,src/render/sparks.cpp,
0x000453F0,DrawScrapes,func,"count=edx list,type=stack",likely,disasm,
0x0054F1A0,g_scrapeTypes,data,"CScrapeType[1] (0x40)",likely,disasm,
0x00460768,g_scrapeRandom,data,CRandom,likely,disasm,
0x00042B00,CGlowPool::Add,func,"this=ecx pos=edx 4 stack ret 0x10",matched,src/render/render_016.cpp,
0x00042BC0,DrawGlowPool,func,"cdecl (pool, texture)",likely,disasm,
```

## Split corrections

- **eatrax ends at 0x2EBDA, not 0x2EB50:** `0x2EB50` (CEATrax::Render, calls Update 0x2EA40 and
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
