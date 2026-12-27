# Wave 1: render leaf TUs (group B_render)

One agent's results for the 13 render TUs in `build/wave1.json` → `B_render`. It covers what
matched, the names found, the matching rules learned, and friction with the workflow. All runs
use the fixed flags `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`. `python tools/progress.py render` picks
everything up (shared stand-ins are included through per-TU wrapper files).

## Results

**15 of 22 attempted functions match.** Ten large functions were not attempted, and one TU
(`render_017`) is not a real TU.

| TU | Matched | Notes |
|---|---|---|
| `render/isnearzero` | 1/1 | `0x3B060` `IsNearZero(CVec4)`: first try |
| `render/flarevertices` | 1/2 | `0x328F0` `Cross` matches. `0x328B0` is NONMATCHING only because it has to be a CVec4 member (see the merge items) |
| `render/pushrendertarget` | 1/1 | `0x3C810` `CGraphicsManager::PushRenderTarget`, with D3D getters inlined from `d3d8ltcg.lib` |
| `render/createshape` | 0/1 | `0x3BFB0` `CShapeParticlePool::CreateShape`: everything but the copy loop matches (EAX/EDX swapped) |
| `render_017` | n/a | `0x42EC0` is the middle of a loop in render/glowsprites's function `0x42BC0`, not a function start |
| `render/addspark` | 0/1 | `0x43FC0` `CSparkPool::Add`: convention (the game passes the pool on the stack and pos in EAX) |
| `render/addshape` | 0/1 | `0x3C0D0` `CShapeParticlePool::AddParticle`: convention (the game passes pos in EAX; the harness puts it on the stack) |
| `render/glowstates` | 1/2 | `0x43280` matches. `0x43020` is 6 instructions off: rep-movsd set-up scheduled before the identity's 1.0f stores |
| `render/matrix2d` | 1/1 | `0x48090` `TransformPoints` (2D affine, CVec2 temporaries) |
| `render/shapeparticles` | 2/2 | `0x3C2A0`/`0x3C790` begin/end draw. `0x3C390` (Draw, 1 KB) not attempted |
| `render/skydome` | 3/3 | `0x323D0`, `0x324A0`, `0x32810`. `0x32020` (dome mesh) and `0x32580` (quad pass) not attempted |
| `render/trailend` | 3/3 | `0x389E0`, `0x38BC0` `LengthSq`, `0x38C00` (SSE asm). `0x38200` (0x7C0 bytes) not attempted |
| `render/sparkpool` | 2/3 | `0x44860`, `0x44A20` match. `0x44470` has the same 6-instruction miss as `0x43020`. `0x44170` (push buffer) not attempted |

Files:
- `src/render/render_0{04,05,08,11,12,13,14,15,17,18,19,20,24}.cpp`;
- `harness/render/*.drv.cpp`;
- shared stand-ins `harness/render/d3d.standins.cpp` and `harness/render/rw.standins.cpp`, pulled in by
  `render_NNN.d3d.cpp`/`render_NNN.rw.cpp` wrappers;
- new headers `include/render/{vec4ext,graphicsmgr,shapeparticles,sparkpool,matrix2d}.h` and
  `include/rw/rwcore_min.h`.

## What these TUs are

Most of this range is particle and effect drawing plus the state set-up around it. It doesn't call
RenderWare much. What it uses most is the **RW Xbox driver's deferred state cache**, through
inlined macros.

- **Render-state cache:**
  - values `0x75D4A0[state]`;
  - dirty flags `0x75DB80[state]`;
  - dirty list `0x75DE20`, with count `0x75DB60`;
  - flushed by `0x1D7040` (compares with D3D's copy at `0x35FB58`).
- **Texture-stage cache:**
  - values `0x75D740[type][stage]`;
  - dirty `0x75D960[type][stage]`;
  - list `0x75D2A0[n][stage]`, with count `0x75D940[stage]`.
- **Per-stage texture:** `0x75DB70[4]`.

The macro shape that matches everywhere (8 functions) is
`if (!dirty[s]) { dirty[s] = 1; list[count] = s; count++; } value[s] = v;`. Writing the list store
first breaks the blocks whose dirty flag is set first in the binary. Every state number and value is
a real XDK 5849 enum (`D3DRS_*`, `D3DTSS_*`, `D3DTOP_*`, `D3DBLEND_*`), so the source uses them.

- **Mesh particles** (`render/shapeparticles.h`): four pools, stride 0x18, built by `0x17E970`.
  - `CreateShape` expands a shape's index list into a vertex buffer.
  - `AddParticle` precomputes the first bounce (gravity −9.8, restitution 0.6).
  - `0x3C2A0`/`0x3C390`/`0x3C790` draw the pools, called from `0x17F770`.
  - Render_016/017/018 is the second draw path: `0x43020` → `0x42BC0`×3 → `0x43280`.
- **Sparks** (`render/sparkpool.h`): 400 point sprites in blocks of 4, inside an object at `+0x1890`.
  - `Add` is `0x43FC0`. Draw is `0x44470` → `0x44860`×4 (stride 0xE150) → `0x44A20`.
  - `0x44170` writes NV2A methods straight into the push buffer.

## Names found (proposed `config/symbols.csv` rows)

```
0x0003B060,IsNearZero(CVec4),func,"v=eax ret al",matched,src/render/isnearzero.cpp,"likely CVec4 header inline (19 callers)"
0x000328B0,CVec4::operator*=(const CVec4&),func,"this=ecx o=stack ret 4 slot=eax",matched-as-member,src/render/flarevertices.cpp,"free form NONMATCHING; member form matches"
0x000328F0,Cross(CVec4),func,"a=ecx b=stack(caller pops) slot=eax",matched,src/render/flarevertices.cpp,
0x00038BC0,LengthSq(CVec4),func,"v=eax ret xmm0",matched,src/render/trailend.cpp,"header inline copy"
0x00038C00,TransformPointsSSE,func,cdecl,matched,src/render/trailend.cpp,"SSE asm; (m, dst, src, n)"
0x000389E0,ResetEffectStates,func,,matched,src/render/trailend.cpp,
0x0003C810,CGraphicsManager::PushRenderTarget,func,"this=edi ret 4",matched,src/render/pushrendertarget.cpp,
0x0003BFB0,CShapeParticlePool::CreateShape,func,"this=edi shape=eax",guess,src/render/createshape.cpp,"NONMATCHING: loop regs"
0x0003C0D0,CShapeParticlePool::AddParticle,func,"this=ecx pos=eax vel=edx spin=edi height=xmm5 ret 0xC",guess,src/render/addshape.cpp,"NONMATCHING: convention"
0x0003C2A0,BeginShapeParticleDraw,func,,matched,src/render/shapeparticles.cpp,
0x0003C390,CShapeParticlePool::Draw,func,"this=edi time=stack",likely,disasm,
0x0003C790,EndShapeParticleDraw,func,,matched,src/render/shapeparticles.cpp,
0x00043020,BeginShapeParticles,func,,guess,src/render/glowstates.cpp,"NONMATCHING: 6 insns scheduling"
0x00043280,EndShapeParticles,func,,matched,src/render/glowstates.cpp,
0x00043FC0,CSparkPool::Add,func,"this=stack pos=eax vel=edi height=xmm5 ret 8",guess,src/render/addspark.cpp,"NONMATCHING: convention"
0x00044170,DrawSparkList,func,"pool=ebx",likely,disasm,"push-buffer writer"
0x00044470,BeginSparks,func,,guess,src/render/sparkpool.cpp,"NONMATCHING: 6 insns scheduling"
0x00044860,DrawSparks,func,cdecl,matched,src/render/sparkpool.cpp,
0x00044A20,EndSparks,func,,matched,src/render/sparkpool.cpp,
0x000323D0,BeginEffectPass,func,,matched,src/render/skydome.cpp,
0x000324A0,EndEffectPass,func,,matched,src/render/skydome.cpp,
0x00032810,PushEffectTarget,func,,matched,src/render/skydome.cpp,
0x00048090,TransformPoints(CVec2),func,"dst,src=stack(caller pops) n=ecx m=eax",matched,src/render/matrix2d.cpp,
0x001DBB70,RwV3dLength,func,cdecl,likely,disasm,"RW API name; sqrtss, result on x87"
0x001DABA0,RwXbSetVertexShader,func,cdecl,guess,disasm,"cached; current at 0x41AAB8; RW name unknown"
0x001DABD0,RwXbSetPixelShader,func,cdecl,guess,disasm,"cached; current at 0x41AABC"
0x001D7040,RwXbFlushRenderStates,func,cdecl,guess,disasm,"applies the dirty render-state list"
0x0034C860,D3DResource_AddRef,func,stdcall,confirmed,disasm+xbsymbol,
0x0034D410,D3DDevice_SetTransform,func,stdcall,confirmed,ghidra,"transforms at device+0xC60, dirty table 0x35BEB4"
0x00351770,D3D_BlockOnTime,func,"time=eax flags=stack ret 4",likely,ghidra,
0x003518E0,D3D_MakeRequestedSpace,func,"stdcall ret 8",likely,ghidra,
0x00387358,g_shapeDefs,data,"CShapeDef[4]",likely,disasm,
0x00387464,kParticleGravity,data,float -9.8,likely,disasm,
0x003FBEE0,kParticleColourScale,data,"CVec4 {.5,.5,.5,0}",likely,disasm,
0x004A1D04,g_effectTarget,data,D3DSurface*,likely,disasm,"+0x4A1D08/0C saved target/depth"
0x004D65E0,g_shapeParticleVS,data,,guess,disasm,"inside g_graphicsManager (+0x470)?"
0x0035BF1C,g_d3dMaxPointSize,data,float 64,guess,disasm,"d3d8ltcg.lib data"
0x0075D4A0,g_rwXbRenderState,data,"[168]",likely,disasm,"RW Xbox state cache (see above)"
0x0075DB70,g_rwXbStageTexture,data,"[4]",guess,disasm,
```

## Matching rules learned

1. **`d3d8ltcg.lib` code gets inlined, and its stand-ins have to copy the library's shape.** The
   XDK's `D3DDevice_GetRenderTarget2`, `GetDepthStencilSurface2`, `SetTransform` and
   `D3DVertexBuffer_Lock2` (with its push-buffer reserve and `BlockOnTime`) are inlined into game
   code. `harness/render/d3d.standins.cpp` reproduces them as `__forceinline` definitions, which
   LTCG inlines across modules exactly like the real library. Four details mattered:
   - **Out-of-line callees need the real body too** (`D3DResource_AddRef`, copied from `0x34C860`).
     LTCG sees that it saves ESI and leaves ECX and `D3D__pDevice` alone, so callers keep the
     surface in ECX across the call. A hook-pointer stand-in clobbers too much; one that writes
     nothing lets the caller cache `Common` in EDX.
   - **Early return vs `if` in the getter changes tail duplication.** `if (s == NULL) return NULL;`
     in `GetDepthStencilSurface2` makes the compiler duplicate the following `SetRenderTarget` call
     into both paths (`0x32810`). It still matches `0x3C810`.
   - **`SetTransform` with a constant state** only gave `lea edi,[dev+0xDE0]` once the stand-in
     computed the address as `(BYTE *)dev + 0xC60 + state * 64`, like the real `0x34D410`. That
     also showed the call is `D3DTS_WORLD`, not a texture transform.
   - **`D3D__DirtyFlags` is pinned** (address-taken) in the stand-ins, because LTCG must not assume
     it is private. The flag load moved below the matrix copy in the same change as a macro
     reorder, so the pin's own effect wasn't isolated.
2. **Library-internal register conventions can be reproduced.** `BlockOnTime` (time in EAX, flags
   on the stack, `ret 4`) came out right once the stand-in was `WINAPI`, loaded the device into a
   saved register first, used `time` early and often, and read `flags` once, late. When `flags`
   was used several times, LTCG swapped them (flags in a register, time on the stack). This is
   pilot rule 5 again.
3. **ICF folds identical stand-ins, and the harness now catches it.** Two stand-ins with the same
   body (`RwXbSetVertexShader`/`RwXbSetPixelShader`) were folded into one. The harness then
   reported "addresses map inconsistently", which is the bijection check the pilot asked for.
   Give stand-ins distinct bodies.
4. **CVec2 code can accumulate by hand.** `0x48090` matched with
   `CVec2 r = m.t; CVec2 a = m.x * p.x; r.x = r.x + a.x; ...; CVec2 b = m.y * p.y; r.x = b.x + r.x;`.
   The products come from `core/vec2.h` operators, which store into a named local and copy out
   through an integer register. The sums stay in registers. Each operand order is fixed: the first
   add must read `r.x + a.x` and the second `b.x + r.x`.
5. **Parameter order moves spill reloads.** With all parameters in the same places (two on the
   stack, ECX, EAX), `TransformPoints(m, count, dst, src)` reloaded `src` and the saved trip count
   in the opposite order after the unrolled loop. Every order with `m` last or third matched.
6. **`float → DWORD` render-state values** use the D3D idiom `*(DWORD *)&f` through a local
   (`FtoDW`). Computing it before the first state set reproduces the early `movss [arg slot]`.
   VC reuses a dead stack *argument* slot for that local, which is how you can tell the function
   is cdecl (`0x44860`).
7. **A cdecl call to a function whose convention LTCG would otherwise change** (`0x44860` called
   with `push esi; call; add esp,4`) only matched with the function pinned in the driver. The
   game presumably takes its address somewhere; that wasn't checked.
8. **The identity-matrix `rep movsd` near miss** (`0x43020`, `0x44470`, the same 6 instructions).
   The game sets up `mov ecx,0x10; lea esi,[m]` after the `D3DXMatrixIdentity` diagonal stores;
   we get it before them. About 10 variants were tried: chained or explicit identity, the identity
   as the argument, a pointer local, memcpy or struct copy, three address forms in the
   `SetTransform` stand-in, and pinning the RW globals. Since it shows up in two functions the same
   way, the cause is probably the stand-in `SetTransform` or library compile options, not the game
   source.
9. **The particle emitters' conventions don't reproduce.** `0x3C0D0` and `0x43FC0` take a
   pointer in EAX and keep it in ESI, and `0x43FC0` takes `this` on the stack. In the harness,
   LTCG always gives EAX to the first pointer the body uses. Five parameter orders, member vs free
   function, and a driver modelled on the real emitter (`0x1839A5`) made no difference. This
   joins pilot rule 3 ("`this` on the stack, unexplained").
10. **Copy loops: register swaps survive 10 source shapes.** `0x3BFB0`'s index-expansion loop
    differs only in EAX/EDX, with out++, out[i], BYTE* stepping, memberwise copies and so on.

## Merge items

- **`include/core/vec4.h` additions** (the copies live in render TUs because those were the
  first users):
  - `CVec4 CVec4::operator*=(const CVec4 &o)` (`0x328B0`). It must be a member: the free form
    gives `ret` instead of `ret 4`. The member form matched in a scratch case.
  - `Cross` (`0x328F0`), `LengthSq` (`0x38BC0`) and `IsNearZero` (`0x3B060`). These are currently
    in `include/render/vec4ext.h`.
- **`include/rw/rwcore_min.h`** declares the RW state cache as `extern "C"` arrays with descriptive
  names, plus `RwXbSet*` inlines. Other subsystems that set render states (frontend, HUD) will need
  it too.
- **`include/render/graphicsmgr.h`** (`CGraphicsManager`, `g_graphicsManager`) is a minimal
  placeholder. The TU that owns `0x3C8A0` should take it over.
- **`include/render/sparkpool.h` and `shapeparticles.h`** belong with whichever TU owns the
  emitters (`0x17E970`, `0x182F63`, `0x1838E4`), which looks like an effects/debris module.
- **`config/tu_split.csv`:**
  - `render_017` (`0x42EC0`) should be merged into render/glowsprites, and `0x42EC0` removed from
    `config/function_starts_vtable_agent.csv`.
  - `render/trailend`'s last two functions (`0x38BC0` and `0x38C00`) are shared helpers after the
    module's own code. They may start a new TU.
- **Header constants:** every file still carries a `TODO(merge)` line for its H-header includes.

## Friction

1. **No tool to dump a stand-in or caller's code.** Again. I used a scratch `dump.py` around
   `harness.pe_text`/`map_symbols`, and it was needed for every convention problem. Please add
   `harness.py --dump <symbol-substring>`.
2. **Scratch case paths.** In Git Bash, `MSYS_NO_PATHCONV=1` (needed for `/O2`) also stops
   `/c/...` scratch paths from being converted, and the harness then can't find them. Use
   `cygpath -w`.
3. **progress.py and shared stand-ins.** progress.py only globs `harness/<tu>.*.cpp`. Stand-ins
   shared across TUs need one-line `#include` wrapper files per TU. A `harness/<dir>/*.shared.cpp`
   convention, linked automatically, would be simpler.
4. **XDK headers work in the harness.** `#include <xtl.h>` plus `<d3dx8math.h>` (after `xtl.h`)
   compiles fine with the harness flags. Real enum names are worth using: they made every state
   function readable and checkable.
5. **A D3D/RW stand-in library is now the bottleneck.** The remaining big functions here (`0x3C390`,
   `0x32580`, `0x32020`, `0x44170`, `0x38200`) all need more d3d8ltcg internals:
   - `SetVertexShaderConstant4` (`0x34F8F0`, register in ECX, data in EAX);
   - `SetPixelShaderConstant` (`0x34E9A0`);
   - `BeginPush` (`0x351C20`);
   - RW matrix/draw functions (`0x1CF153`, `0x1CF251`, `0x1D7D10`, `0x1D7D30`).

   `harness/render/d3d.standins.cpp` is a start that other agents can reuse.
