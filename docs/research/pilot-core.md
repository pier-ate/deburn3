# Pilot: core maths types and the first TUs (0x11000-0x11FA8)

Results and lessons from the core pilot: the shared maths headers in `include/core/` and the
code at the start of `.text`. The flags are the usual `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`.

## Results

`python tools/progress.py core` gives **18 of 25 matched** (1436 bytes).

| File | Matched | Notes |
|---|---|---|
| `src/core/vec4.cpp` | 16/19 | out-of-line copies of header inlines, 0x114E0-0x11FA8 |
| `src/core/random.cpp` | 1/1 | `CRandom::Float` (0x48760) |
| `src/core/loadqueue.cpp` | 1/5 | `CLoadQueue`, 0x11030-0x114DF. The four misses are calling-convention or register-choice differences only |

`harness/core/verify_maths.cpp` rebuilds the earlier matches from the shared headers, and all
6 match: `Floor` (0x1AF40), `AtanDeg` (0xBFAE0), `CVec2::operator*`/`operator-` (0x2DDC0/0x2DD80),
`IsNearZero` (0x19FB0, which uses `Abs`) and `CVec4::operator*` (0x11610). It's a manual case that
`progress.py` doesn't run, so other TUs' functions aren't double-counted:

```sh
python tools/harness.py harness/core/verify_maths.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"
```

## What the start of `.text` really is

`config/tu_split.csv` rows 0 and 1 (`vecctor_iter.cpp`, `vec4.cpp`) are wrong:

| Range | What | Source |
|---|---|---|
| 0x11000-0x1102F | `` `vector constructor iterator' `` (`??_H`): stdcall, `ret 0x10`, `call ebx` with `this` in ECX, `lea ebx,[ebx]` loop padding. Called by game code and by RW/CRT code (0x24E206 and later) with the ICF-shared empty constructor 0x1A9C40 (`mov eax,ecx; ret`) | compiler-generated, not written. The harness couldn't make VC emit it (arrays of empty-ctor objects, `new[]`, member arrays, `noinline` ctors all become inline loops), so it's unverified |
| 0x11030-0x114DF | `CLoadQueue`: ctor, `Abort`, `Update`, `Load`, `Cancel`. A 24-entry ring of file loads at `CB3Game+0x7C3C` (0x4AEDDC), constructed from `CB3Game`'s ctor (0x15C42) | `src/core/loadqueue.cpp`. Probably the first game TU in link order |
| 0x114E0-0x11FA8 | out-of-line copies of maths header inlines | `include/core/*.h`, recorded in `src/core/vec4.cpp` |
| 0x11FB0- | pad/input helpers called once from 0x12AC0: that module's own code | (app; CSV `app/carviewer.cpp`) |

## Rule: where out-of-line copies of header inlines go

This is the main new LTCG layout fact, and it decides how every shared header must be written.
It comes from a scratch experiment in `place/` under the session scratchpad: headers h1.h and
h2.h with inline functions, modules a.cpp and m.cpp, and `/OPT:REF /LTCG`. Calls are forced out of
line by taking addresses or with `#pragma inline_depth(0)`.

1. VC 7.1 /Ob1 inlines `inline` functions, including ones that contain `__asm`, at most call sites.
   Some call sites still call an out-of-line COMDAT copy. In the game these sites are in big
   functions that ran out of inlining budget, e.g. `CVec4::GetX` (0x11540) is called from 0x19FFA0
   while lerps next to the call are inlined. The copy keeps an **LTCG custom convention**
   (`GetX`: this=EAX, result in XMM0).
2. The copy is emitted by the **first module in link order that uses the function**, even if that
   module inlined every one of its own uses. A module that only includes the header doesn't count.
3. Inside that module, the copy is at the function's **textual (definition) position**, which
   puts header functions before the module's own functions. The order is
   `f1 f2 f3 fa1 g1 g2 fa2 …` for `#include "h1.h"`, `fa1`, `#include "h2.h"`, `fa2`.

Consequences:
- **Address order inside a run of copies is header definition order.** The headers in
  `include/core/` define their functions in the same order as 0x114E0-0x11F10:
  - `Min`, `Max` (maths.h);
  - then vec4.h: `GetX`, `GetY`, `SetY`, `operator-`, `operator*=`, `operator*`, `Normalise`,
    `operator=`, `GetZ`;
  - then matrix.h: `operator*`, `operator*=`, `Rotation`, `operator=`, `GetQuat`, `QuatRight`,
    `QuatUp`;
  - then colour.h: `CRGBA::Set`.

  Keep this order when you add functions.
- A run of copies sits at the **start** of a module. Lone functions at CSV TU starts are copies of
  this kind: `Floor` at 0x1AF40 (start of `profile/profile`), `AtanDeg` at 0xBFAE0 (start of
  `carstats`), `CVec2::operator-`/`operator*` at 0x2DD80/0x2DDC0.
- A copy belongs to the module that owns it, not to a maths TU. The pilot keeps the annotations
  in `src/core/vec4.cpp` (see below). The integrator may want to move them to the owning module's
  file once it exists.

## How header inlines are annotated and harnessed

- `include/core/defs.h` defines `HEADER_INLINE(decl)`, a marker that expands to nothing. The
  annotation goes in a `src/` file:
  ```cpp
  // FUNCTION: 0x00011540 ?GetX@CVec4@@
  HEADER_INLINE(float CVec4::GetX() const)
  ```
  The marker is needed because the harness only reads annotations from the files it is given
  (never headers), and `FUNC_RE` needs a code line with `(` after the annotation. Without a
  non-comment line between entries, one annotation's regex match swallows the next. **Tool
  proposal:** let `harness.py`/`progress.py` read `// FUNCTION:` annotations from headers included
  by the source, so the annotation can sit on the inline definition itself.
- **The driver forces the copies with `#pragma inline_depth(0)`** placed before `HarnessEntry`, and
  undone with `#pragma inline_depth()` at the **end of the file**. Inline functions are compiled
  at the end of the module, under the pragma state in force there. Without the reset, inline
  functions that call other inline functions stop inlining them (`CMatrix::operator*=` then calls
  `operator=`). With the pragma, all 16 matches keep the game's register conventions.

## Type layouts

| Type | Layout | Header |
|---|---|---|
| `CVec4` | `__declspec(align(16))`, `union { __m128 v; struct { float x, y, z, w; }; }`, empty ctor, ctor from `__m128` | vec4.h |
| `CMatrix` | `align(16)`, `CVec4 row[4]` (right, up, at, pos), affine, row vectors | matrix.h |
| `CVec2` | `align(8)`, `float x, y` | vec2.h |
| `CRGBA` | 4 bytes r,g,b,a; float colour 1.0 = 128, clamped to 255 | colour.h |
| `CRandom` | `int a, b` | random.h |
| `CLoadRequest` | 0x50: `char name[0x40]`, `bool *done`, `void *buffer`, `int size`, `int id` | loadqueue.h |
| `CLoadQueue` | 24 requests, `CStream *` at 0x780, flags at 0x784/0x785, head/tail/nextId at 0x788/0x78C/0x790 | loadqueue.h |

## Matching rules learned (with evidence)

1. **The union matters for copies** (0x115C0, 0x116A0, 0x11570, 0x11610). With the `__m128`/float
   union, `return *this;` copies through four integer moves. A named local whose `__m128` was
   assigned (`CVec4 r; r.v = …; return r;`) is forwarded straight into the return slot as one
   `movaps`. Copying a local that inline asm or `_mm_store_ps` wrote goes through integer moves.
2. **`operator=` and `operator*=` return `CVec4` by value**, not by reference (0x116A0, 0x115C0).
   `CMatrix::operator=` returns a reference (0x11AF0: this=EAX, src=ECX, 4 `movaps`).
3. **Inline asm that names `this` or a parameter forces it into memory, which changes the
   convention:**
   - `CMatrix::operator*` (0x116E0) has `mov esi, this` / `mov edi, b` in asm. It keeps the
     **standard `__thiscall`**: ECX is spilled to a stack slot (`mov [esp+0xc],ecx; mov esi,[esp+0xc]`),
     and the hidden return pointer and `b` are on the stack (`ret 8`). Copying `this` to a local
     pointer first gives the body but not the convention.
   - `CVec4::operator-` (0x11570) has `mov esi, this` too, but gets **`this` on the stack
     (callee-pop `ret 4`) and the return slot in EAX**.

   "this on the stack" is therefore a hint of inline asm, but not proof: `CVec2::operator-`
   (0x2DD80) gets it from plain C.
4. **The matrix multiply is hand-written SSE asm**, recognisable by its strictly sequential
   `movss/shufps/mulps [mem]/addps` per row with xmm0/xmm1 only. Compiler intrinsics get
   rescheduled. `operator*=` (0x117E0) repeats the asm rather than calling `operator*`: an
   inlined asm `operator*` wasn't inlined into it.
5. **Integer `Min`/`Max` are MMX inline asm** (0x114E0/0x11510): `movd/pcmpgtd/pand/pandn/por`, the
   result through a stack slot because of `emms`, params read in place (cdecl). The `_mm_*`
   intrinsic version gets an EBP frame, `movq` spills and a different `emms` position. So
   0x114E0 is **Min** and 0x11510 is **Max**; `symbols.csv` has them the other way round.
6. **`Sqrt` is inline asm too** (`sqrtss xmm0, x; movss r, xmm0`, from 0x11B10). It gives
   `movss [x],xmm; sqrtss xmm0,[x]; movss [r],xmm0`. `_mm_sqrt_ss` gives a `movaps` round trip
   instead. `Normalise` (0x11640) does use the `_mm_sqrt_ss` intrinsic, which gives
   `movaps [esp],x; sqrtss; movss [esp]; movaps` there.
7. **VC 7.1 reassociates and reorders float `+`.** In 0x11B10 the trace `m00+m11+m22` is computed
   as `(m22+m11)+m00`. The operand order of a commutative pair is decided by the compiler, not by
   the source: 64 source orderings gave identical code. The same sums ordered differently when
   accessed as `m[i][j]` through a pointer vs `row[i].x`. In `QuatUp` (0x11E50), though, swapping
   the operands of a product *did* change the code. Try both orders, then move on.
8. **Compute into locals, then store** (0x11F10 `CRGBA::Set`). Four `Min` results computed into
   `int` locals and stored as bytes afterwards matches. Assigning each byte directly interleaves the
   stores with the calls.
9. **Header `const float` used by address** (`kVec4One`, 0x3832AC). `_mm_load1_ps(&kVec4One)`
   gives `mov ecx, imm; movss xmm0,[ecx]`. Each module that uses it gets its own `.rdata` copy:
   0x383200-0x3832C3 is a per-module group of such constants, repeated from 0x3832C4.
10. **`this` and argument registers still depend on the call sites.** `CLoadQueue`'s ctor gets EAX
    instead of EDX; `Cancel` gets `id` in EAX (copied to EDI) instead of EDI. In both, only the
    registers differ.

## Header API (include/core)

- `defs.h`: `HEADER_INLINE(decl)`.
- `maths.h`:
  - constants `PI`, `DEG_TO_RAD`, `RAD_TO_DEG`, `SQRT2`;
  - MMX asm `Min(int,int)`, `Max(int,int)`;
  - x87 asm `Abs`, `Sin`, `Cos`, `ATan2(y,x)`, `Floor`;
  - `AtanDeg(t)`;
  - SSE asm `Sqrt`.
- `vec4.h`: `CVec4`:
  - `GetX/GetY/SetY/GetZ`;
  - `operator-()` (asm), `operator*=(float)`, `operator*(float)`, `operator*(const CVec4&)`
    (componentwise), `operator+(float)`, `operator=`;
  - `Normalise()` (xyz length, scales all four lanes).
- `matrix.h`:
  - `CMatrix`: `operator*`, `operator*=` (asm), `static Rotation(axis, degrees)`, `operator=`,
    `GetQuat(CVec4&)`;
  - free `QuatRight(q)`, `QuatUp(q)`.
- `vec2.h`: `CVec2` (`operator-`, `operator*(float)`).
- `colour.h`: `CRGBA::Set(const CVec4&)`.
- `random.h`: `CRandom::Float()` (non-inline, `src/core/random.cpp`) and `kRandScale` (header block H1).
- `loadqueue.h`: `CLoadQueue`, `CLoadRequest`, stand-in declarations of `CStream`, `CFileDevice`
  (`g_fileDevice` 0x4AED9C, `Open` 0x1B33A0, this=ESI) and `ShowDiscError` (0x214B0).

## Not matched (best attempts left in place)

- **0x11900 `CMatrix::Rotation`.** The original calls the out-of-line `Normalise` instead of
  inlining it, and takes the return slot on the stack (caller-pop). The rest has the same shape:
  inlined asm `operator-` with `this` spilled, splats, scalar cross terms. The likely cause is
  inlining budget inside the copy. Unresolved.
- **0x11B10 `CMatrix::GetQuat`.** One commutative operand pair differs (rule 7).
- **0x11D90 `QuatRight`.** The `1.0f` load is scheduled early; 128 variants tried.
- **`CLoadQueue` ctor, `Update`, `Load`, `Cancel`.** Convention and register choice only:
  - `Load` takes all args on the stack (`ret 0x14`). `__stdcall` plus taking its address
    reproduces that, but the game never takes its address.
  - `Update` needs stand-ins for `CFileDevice::Open` (this in ESI) and `ShowDiscError`
    (callee-pop stack args) with the real register use.

## Friction

- `src/` + annotation is the only thing `progress.py` counts, so header inlines need the
  `HEADER_INLINE` marker workaround (tool proposal above).
- The harness puts the build directory for a case outside the repo under a name like
  `build/harness/..__..__…` (harmless, but ugly). Scratch cases are easier in the repo's `build/`.
- Git Bash: `MSYS_NO_PATHCONV=1` also stops conversion of the script path, so tools must be
  called with Windows paths (`C:/…/tools/xdk.py`).
- Commas in the type argument of `PIN_METHOD` break the macro. Use a typedef.

## Proposed `config/symbols.csv` rows (not added: config/ is not mine)

```
0x00011000,`vector constructor iterator',func,stdcall,likely,disasm,"compiler-generated ??_H; ctor 0x1A9C40"
0x00011030,CLoadQueue::CLoadQueue,func,this=edx,guess,core/loadqueue,"queue at 0x4AEDDC (CB3Game+0x7C3C)"
0x00011080,CLoadQueue::Abort,func,this=esi,matched,core/loadqueue,
0x000110E0,CLoadQueue::Update,func,this=edi,guess,core/loadqueue,
0x00011240,CLoadQueue::Load,func,"all stack, ret 0x14",guess,core/loadqueue,"returns request id"
0x000113F0,CLoadQueue::Cancel,func,"this=esi id=edi ret=al",guess,core/loadqueue,
0x000114E0,Min,func,cdecl,matched,core/vec4,"MMX inline asm (symbols.csv had MaxInt_MMX?)"
0x00011510,Max,func,cdecl,matched,core/vec4,"MMX inline asm"
0x00011540,CVec4::GetX,func,"this=eax ret=xmm0",matched,core/vec4,
0x00011550,CVec4::GetY,func,"this=eax ret=xmm0",matched,core/vec4,
0x00011560,CVec4::SetY,func,"this=eax a=xmm0",matched,core/vec4,
0x00011570,CVec4::operator-,func,"this=stack ret=eax callee-pop",matched,core/vec4,"inline asm"
0x000115C0,CVec4::operator*=,func,"this=ecx s=xmm0 ret=eax",matched,core/vec4,
0x00011610,CVec4::operator*,func,"this=edx s=xmm0 ret=eax",matched,core/vec4,
0x00011640,CVec4::Normalise,func,this=eax,matched,core/vec4,"1.0f at 0x3832AC"
0x000116A0,CVec4::operator=,func,"this=ecx o=stack ret=eax callee-pop",matched,core/vec4,
0x000116D0,CVec4::GetZ,func,"this=eax ret=xmm0",matched,core/vec4,
0x000116E0,CMatrix::operator*,func,thiscall,matched,core/vec4,"SSE inline asm"
0x000117E0,CMatrix::operator*=,func,thiscall,matched,core/vec4,"SSE inline asm"
0x00011900,CMatrix::Rotation,func,"axis=eax deg=xmm0 ret=stack",guess,core/vec4,
0x00011AF0,CMatrix::operator=,func,"this=eax o=ecx",matched,core/vec4,
0x00011B10,CMatrix::GetQuat,func,"this=eax q=ecx",guess,core/vec4,
0x00011D90,QuatRight,func,"q=edx ret=eax",guess,core/vec4,
0x00011E50,QuatUp,func,"q=edx ret=eax",matched,core/vec4,
0x00011F10,CRGBA::Set,func,"this=esi c=ecx",matched,core/vec4,
0x00048760,CRandom::Float,func,"this=eax ret=st0",matched,core/random,
0x004AEDDC,g_loadQueue,data,,likely,core/loadqueue,"CB3Game+0x7C3C"
0x004AED9C,g_fileDevice,data,,guess,core/loadqueue,"CFileDevice*"
```
