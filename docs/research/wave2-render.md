# Wave 2: render (assignment W2D_render)

What one agent did on the render header merges (PROGRESS.md item 2a) and the wave-2 render TUs
(`config/waves/wave2.json` → `W2D_render`: shadow, eatrax, skids, render/zoomblur). Flags were always
`/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`. The baseline is `build/agent_w2d/before.json`, and each
step was checked across **all** subsystems with `build/agent_w2d/check.py ""`.

## Results

| Measure | Before | After |
|---|---|---|
| render harness (`progress.py render`) | 18/24 | **32/45** |
| regressions (all subsystems, after every step) | | **0** |

Gains in other subsystems during the run came from the other wave-2 agents.

| TU | Matched | Notes |
|---|---|---|
| `render/flarevertices` | 2/2 (was 1/2) | `0x328B0` is now `CVec4::operator*=(const CVec4&)` in core and matches |
| `render/isnearzero` | 1/1 | `IsNearZero` is now a header inline (see below); still matches with `inline_depth(0)` |
| `skids` (new) | 6/10 | see below |
| `shadow` (new) | 1/1 | only `0x43B80` attempted |
| `eatrax` | — | not attempted (`0x2DF00` is 0x89D bytes, `0x2E7A0` 0x29E) |
| `render/zoomblur` | — | not attempted (3 functions, 8.6 KB; `0x461C0` is 0x130D bytes) |

The large functions skipped in wave 1 (`0x32020`, `0x32580`, `0x38200`, `0x3C390`, `0x44170`)
were not attempted either. Skids' `DrawSkids` was the larger push-buffer function attempted
instead, and it produced the immediate-mode D3D stand-ins that `0x44170` also needs.

### skids (`src/render/skids.cpp`, `include/render/skids.h`)

This is the skid-mark manager at `effects+0x3A370`. Its call sites are `0x17F24B` (Init),
`0x17F33C` (Update), `0x17F7B1` (Render) and `0x1808B3`/`0x18090C` (per-wheel AddPoint).

| VA | Function | Status |
|---|---|---|
| `0x3B0B0` | `CSkidMgr::CopyPoint` | MATCH |
| `0x3B0E0` | `CSkidMgr::Init` | MATCH |
| `0x3B180` | `CSkidMgr::Update` | NONMATCHING: the inner loop addresses the list from `&count` in the game but from `&skids` here (about 20 loop shapes tried; the code is otherwise identical) |
| `0x3B240` | `CSkidMgr::Alloc` | MATCH |
| `0x3B2B0` | `CSkidMgr::Render` | MATCH |
| `0x3B350` | `CSkidTrail::AddPoint` | NONMATCHING: the game spills `now` and reloads XMM1 after the `CopyPoint` call |
| `0x3B430` | `CSkid::AddPoint` | NONMATCHING: register allocation; the game re-reads `numPoints` after `Normalise` |
| `0x3B6B0` | `BeginSkids` | MATCH (its identity `rep movsd` is scheduled the way our build does it) |
| `0x3B920` | `EndSkids` | MATCH |
| `0x3BA10` | `DrawSkids` | NONMATCHING: the colour float→int conversions |

## Matching rules learned

1. **A tiny inline container class fixes a "reload after test".**
   - `Alloc` began `mov eax,[n]; test; jne; xor eax,eax; ret; mov eax,[n]`, which re-reads
     the count and does an explicit `xor`.
   - Plain `if (numFree == 0) return NULL;` reuses EAX instead, and seven spellings of it all
     did the same.
   - Wrapping the free list in `struct CSkidStack { CSkid **items; int count; IsEmpty(); Push();
     Pop(); }` reproduced the game's code.
   - So the reload is a sign of an inlined member predicate.
2. **A dead loop counter in the caller means a parameter that LTCG dropped.**
   - `Render` keeps `inc ebx` (the type index) live, although nothing reads it.
   - It matched once `DrawSkids` took an extra `int typeIndex` that it never uses. LTCG removes
     the parameter from the callee, but the caller's induction variable survives.
   - Reading the list as `CSkid **list = lists[t].skids; int n = lists[t].count;` also set the
     loop base to `&lists[t]`.
3. **`if (0) { __asm mov eax, this }` (dead asm) reproduces `this` on the stack with `ret 4`**
   (`Render`, the same trick as core/loadqueue).
4. **Element-wise stores of `pos`, `points` and `numPoints` fixed the induction pointer in
   `Init`.** The game's base register points at `typeIndex` (+0x11). Writing `typeIndex = -1`
   first, then `points`, then `backPoints` matched; the scheduler restores the store order.
   Writing through a `CSkid &` reference unrolled the loop by 4.
5. **XMM liveness across calls differs from the harness in two places.**
   - `CSkidTrail::AddPoint`: the game spills a float across the call to the leaf `CopyPoint`,
     which only touches XMM0. In the harness LTCG keeps it in XMM1.
   - `CSkid::AddPoint`: the game re-reads a `char` member after a call to `Normalise`
     (0x11640). The harness caches it in BL.
   - Both callees are byte-identical in our build. One hypothesis: the game had no
     interprocedural summary for these two callees when it compiled the callers (both
     callees have an aligned `and esp` frame). That is unconfirmed.
   - Experiments ruled out the obvious fixes. A `__stdcall` `CopyPoint` changed nothing. As a
     header inline, `CopyPoint` was inlined, which the game doesn't do.
6. **The game fuses float→int differently.** The game converts each lerped colour component
   with `movss [esp+N],x; cvttss2si r,[esp+N]` into consecutive stack slots, then masks the
   ints to bytes. Every way of writing it here behaves differently:
   - `(int)` followed by a byte mask, or `D3DCOLOR_ARGB`, becomes x87 + `_ftol2`, because VC
     folds it into an unsigned conversion;
   - a `float c[4]` array goes through `_ftol2` too;
   - `_mm_cvtt_ss2si(_mm_load_ss(&f))` gives SSE, but the conversion is delayed;
   - plain `int` values kept live across a call give `cvttss2si r, xmm`.

   This is the same open issue as `CDspFilter::ToFixed` (`include/audio/dspfilter.h`). The game
   packs the colour as `c3<<24 | c1<<16 | c2<<8 | c0`. That is a strange channel order, and the
   type table's field order may be wrong.

## Merges done (item 2a)

1. **`MaxF`:** removed from `render/shapeparticles.h`, and the `RENDER_SHAPEPARTICLES_H` guard
   is gone from `core/maths.h`.
2. **`include/render/vec4ext.h` deleted.** Its helpers moved into `core/vec4.h` in address order:
   - `CVec4::operator*=(const CVec4&)` (0x328B0) is a member placed after the
     `NormaliseLength` declaration;
   - `LengthSq` (0x38BC0), `kVec4ZeroLenSq` and `IsNearZero` (0x3B060) come after `Vec4Cross`.
   - Render's `Cross` is now core's `Vec4Cross`; render/flarevertices annotates `?Vec4Cross@@`.
3. **`IsNearZero` is an `inline`, not a plain function.**
   - `CSkid::AddPoint` (0x3B4C1) inlines it, and `/Ob1` only inlines `inline` functions.
   - So `0x3B060` is a header-inline COMDAT copy. It sits right before the skids module, which
     is its first user.
   - `isnearzero.cpp` is now a `HEADER_INLINE` marker, and its driver uses
     `#pragma inline_depth(0)`.
   - Expect `ltcgfull` to drop it, like the other header-inline copies.
4. **`include/rw/rwcore_min.h` merged into `include/rw/rwcore.h` and deleted.** It adds the
   `RwUInt32`/`RwUInt8`/`RwV3d` types, `RwV3dLength`, the RW Xbox shader and state setters, and
   the state-cache arrays. All users were updated.
5. **Header constants.** All 14 `TODO(merge)` lines in `src/render` were replaced by
   `core/hconst.h` or `core/hconst/hN.h` includes. Each follows its TU's `header_blocks` in
   `build/map/xcu_segments.csv`, and all 14 agreed with the comments.
6. **Not done:** owners for `render/twod.h` and `g_frameTime`. Those need other subsystems'
   TUs.

The shared harness `harness/render/d3d.standins.cpp` changed:
- `D3DDeviceState` gained `stateFlags` (+8);
- it has new `__forceinline` immediate-mode stand-ins: `D3DDevice_Begin` and `D3DDevice_End`
  (with `0x358FB0` `D3D_SetStateUP` and `0x351490` `D3D_KickOff`), plus
  `SetVertexDataColor`, `SetVertexData2f` and `SetVertexData4f`.

Their push-buffer writes reproduce `0x3BBFA`–`0x3BF89` except for one detail: the game does
`Begin`'s flag update as an `or [esi+8],0x800` read-modify-write. These stand-ins also cover
`0x44170`.

## Proposed `config/symbols.csv` rows

```
0x0003B0B0,CSkidMgr::CopyPoint,func,"from=eax to=ecx src=edx dst=stack ret 4",matched,src/render/skids.cpp,"this unused"
0x0003B0E0,CSkidMgr::Init,func,"this=edx ret al",matched,src/render/skids.cpp,
0x0003B180,CSkidMgr::Update,func,"this=edi",guess,src/render/skids.cpp,"NONMATCHING: loop base register"
0x0003B240,CSkidMgr::Alloc,func,"this=ecx type=edx",matched,src/render/skids.cpp,
0x0003B2B0,CSkidMgr::Render,func,"this=stack ret 4",matched,src/render/skids.cpp,
0x0003B350,CSkidTrail::AddPoint,func,"this=edi type=edx mgr,pos,normal,mat=stack ret 0x10",guess,src/render/skids.cpp,"NONMATCHING: xmm spill"
0x0003B430,CSkid::AddPoint,func,"this=esi pos=ecx mat=eax normal=stack ret 4",guess,src/render/skids.cpp,"NONMATCHING: reg alloc"
0x0003B6B0,BeginSkids,func,,matched,src/render/skids.cpp,"also called from 0x44E87"
0x0003B920,EndSkids,func,,matched,src/render/skids.cpp,
0x0003BA10,DrawSkids,func,"type=edi skids,count=stack",guess,src/render/skids.cpp,"NONMATCHING: float->int"
0x00043B80,ResetAlphaBlend,func,,matched,src/render/shadow.cpp,"16 callers"
0x000328B0,CVec4::operator*=(const CVec4&),func,"this=ecx o=stack ret 4 slot=eax",matched,src/render/flarevertices.cpp,"header inline (core/vec4.h)"
0x000328F0,Vec4Cross,func,"a=ecx b=stack slot=eax",matched,src/render/flarevertices.cpp,"header inline (core/vec4.h)"
0x0003B060,IsNearZero(CVec4),func,"v=eax ret al",matched,src/render/isnearzero.cpp,"header inline (core/vec4.h); inlined in 0x3B430"
0x00358FB0,D3D_SetStateUP,func,,guess,disasm,"d3d8ltcg internal: applies dirty device state before Begin"
0x00351490,D3D_KickOff,func,"stdcall 1 arg",guess,disasm,"called from End when stateFlags&0x1000"
0x003E7BC8,g_skidTypes,data,"CSkidType[5] (0x50 each, 'fxskid')",likely,disasm,
0x003FBD10,g_skidLift,data,"CVec4 {0,0.0854,0,0}",likely,disasm,
0x00754B90,DrawSkids_s_unused_guard,data,,guess,disasm,"guard of an unused function-local static"
0x004A1D29,g_shadowFlag,data,byte,guess,disasm,"cleared by 0x43B80"
```

## Split corrections

- **`render/isnearzero` (0x3B060).** It is a header-inline copy (`IsNearZero`) at the head of the skids
  module, which is its first user. It still has its own XCU segment (63), so it was left as a TU
  with a `HEADER_INLINE` marker.
- **`skids` starts at 0x3B0B0** with `CopyPoint`. That is a real member, not a header copy:
  making it inline caused it to be inlined.
- **`0x2DDF0` (`CTexDict::Find`, track/texdict)** is called by eatrax and skids. That is consistent
  with the split.

## Friction

- `harness.py --show` prints each function's diff *before* its header line, so slicing the
  output by header is off by one. A one-line note in the tool's help would avoid that.
- Variant testing made the work much faster. The script is `build/agent_w2d/variants.py`
  (`<tu> <va> <variants file>`): it rewrites one annotated function per variant and reports
  diff counts. It is worth promoting to `tools/`.
- Progress numbers moved during the run because other agents were working in parallel. Per-file
  baselines (`check.py`) were essential to tell a regression from their changes.
