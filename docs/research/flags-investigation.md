# Compiler flags investigation

How we pinned down the compiler flags of Burnout 3's game code (`0x11000`–`0x1CF05E`). We matched
17 more game functions in the LTCG harness and rebuilt every case under about 20 flag sets.
Along the way we found several new matching rules that will matter for every future decompiled
function, especially float code.

Toolchain: XDK 5849 VC 7.1 (`CL 13.10.3077`, `LINK 7.10.3077`), `tools/harness.py`, with
`/GL` + `/LTCG`.

## Result in one paragraph

The game code is consistent with **one** flag set everywhere we looked:

```
cl /c /O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL      (defaults: /Gd /Zp8, no /Op, no /J, no /GS, no /EH)
```

- `/O2` vs `/Ox`, and `/G5` vs `/G6` vs `/GB`, are **not distinguishable, and the choice doesn't
  matter**: VC 7.1 produces byte-identical code for each pair (details below).
- `/Op`, `/Oy-`, `/Os`, `/Oi-`, `/Oa`, `/Ow`, `/J`, `/G7` and dropping `/arch:SSE` each break at
  least one matched function, and every one of them is ruled out by at least two functions.
- `/Ob1` is confirmed indirectly. `/Ob2` with `__declspec(noinline)` on the targets reproduces the
  same code, but without it LTCG inlines tiny single-caller functions that the game keeps
  out of line.
- No game function we looked at shows signs of different flags. The "packed island" at
  `0x6CDA8` (see `game-architecture.md`) turns out to be switch arms of a larger function, not a
  separate non-`/GL` file.

The x87 code in the game is **not** a sign of `/Op` or of non-SSE files. Most of it is
**inline-asm maths helpers** (`fabs`, `fsin`, `fcos`, `fpatan`, `fptan`, floor). The rest is
compiler x87 for unsigned conversions, `double` maths and `_ftol2`. See
[Why the game has x87 code](#why-the-game-has-x87-code).

## Functions matched in this investigation

The case files are in the git tag `decomp-archive`, `research/phase1/harness/flags/`. Names are placeholders. "Convention"
is what LTCG chose, as reproduced by the harness.

| VA | Placeholder name | What it does / why it was chosen | Convention | Case | Match |
|---|---|---|---|---|---|
| `0x48760` | `CRandom::Float` | Two-word additive RNG, `(float)(unsigned)a * scale`. x87 unsigned→float (`fild` + `fadd 2^32`), returns in **ST0** | this=EAX | `flags_rng` | yes |
| `0x19FB0` | `IsNearZero(float)` | `Abs(v) <= 1/65536` using the **inline-asm** Abs | v=XMM0, ret AL | `flags_pad` | yes |
| `0x20DB0` | `CPad::AxisA0` | Pad axis with activity timestamp and clamp to 1; asm Abs + SSE compares | this=ECX, ret XMM0 | `flags_pad` | yes |
| `0x20CE0` | `CPad::AnyButton` | Loop over 28 buttons; `fild`/intrinsic `fabs`/`fucomip` (x87 compare, P6) | this=EAX | `flags_pad` | yes |
| `0xF3170` | `CSprite::SetAngles` | `(unsigned short)(deg/180*65535)` ×2 through x87 + `_ftol2` | this=ESI, 2 floats on stack, `ret 8` | `flags_ftol` | yes |
| `0xF31B0` | `CSprite::SetScale` | Same, without the angle scaling | this=ESI, `ret 8` | `flags_ftol` | yes |
| `0xBFAE0` | `AtanDeg(float)` | Inline-asm `fpatan` (atan2(x,1)) × 57.2958 | float on stack, ret XMM0 | `flags_ftol` | yes |
| `0x2DDC0` | `CVec2::operator*(float)` | Returns an 8-byte struct by value; **EBP frame** with no `and esp` | this=ECX, s=XMM0, ret slot=EAX | `flags_vec2` | yes |
| `0x2DD80` | `CVec2::operator-(const CVec2&)` | Same shape | **this on the stack**, operand=ECX, ret slot=EAX, `ret 4` | `flags_vec2` | yes |
| `0x173D0` | `UpdateNumberSeparators` | `switch` over the language: byte index table + 3-entry jump table, writes `' '`/`'.'`/`','` | none | `flags_switch` | yes |
| `0x10FBC0` | `CEntity::Category` | `switch` on a plain `char` (movsx), 8-entry jump table, `neg/sbb` select | this=ECX | `flags_switch` | yes |
| `0x5FF80` | `CreateTracker` | `memset` intrinsic (`rep stosd`) on a global, then field stores | desc=EDX, ret EAX | `flags_memset` | yes |
| `0x2AEA0` | `ReceiveSnapshot` | Struct assignment (`rep movsd` ×0x18) + variable `memcpy` intrinsic | none | `flags_memcpy` | **near**: two loads swapped |
| `0x190220` | `CSnapshotBuffer::Prepare` | Callee of the above (bonus) | this=ESI | `flags_memcpy` | yes |
| `0x17750` | `CInput::ActivePadsConnected` | `char` loop counter (`inc cl; cmp cl,2`), `char` indices with movsx | this=EDX | `flags_loops` | yes |
| `0x4E300` | `CMeshPart::SetHidden(bool)` | Loop that keeps EBP as a general register (`/Oy`); bounds re-read every iteration | this=EDI, bool on stack, `ret 4` | `flags_loops` | **no** |
| `0x1AF40` | `FloorF(float)` | Function body entirely inline asm (`fist/fisub`, sign of the remainder), then `cvtsi2ss` | float on stack, ret XMM0 | `flags_asmfloor` | yes |

That's **15 of 17 matched**, plus `0x18BB0` (`CLock::TryAcquire`, already matched in case 07),
which matched again as a stand-in. `flags_variants.cpp` holds the source-shape variants behind the
rules below (it is expected to fail on the variants marked "no").

### The two that don't match

- **`0x2AEA0`**: the original loads the memcpy **source** (`mov esi,[0x4D5148]`) before the
  **destination** (`mov edi,[0x64B300]`). Every shape we tried loads the destination first:
  - plain `memcpy(g.data, g_inData, n)`;
  - two `memcpy`s;
  - `src`/`dst`/`n` hoisted into locals in various orders;
  - `src` read before the struct copy;
  - a `struct { hdr*, data* }` global;
  - `unsigned char*` types;
  - a `CopyIn` inline wrapper.

  Writing it as a method of the global buffer was worse: the harness passes `this` in EBX instead
  of folding it to `0x64B288`. Everything else matches, including the struct copy, the
  `shr/rep movsd/and/rep movsb` sequence and the tail.
- **`0x4E300`**: in the harness, LTCG passes the `bool` in EBX and `this` in EDX/ECX. The
  original passes the bool **on the stack** (`push ebx` at all three call sites, `ret 4`) and
  `this` in EDI. Adding three distinct caller functions shaped like the originals (bool kept in
  BL across SSE code, then pushed) did not change it. Four body variants (`flags_loops_try`
  scratch: a helper `SetBit`, a reference, a read-modify-write local, a `while` loop) changed
  the register allocation but never the convention. When LTCG keeps a small argument on the
  stack is an open question (see below).

## Flag matrix

Each column rebuilds every case with one change from the base set. Run
`python research/phase1/harness/flags/run_matrix.py --per-target` to reproduce it (8 builds run
in parallel; it takes about 3 minutes).

Base = `/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL`. `OxBare` = `/Ox /Ob1 /G6 /arch:SSE /GL` (that is,
without `/GF /Gy`). `Ob2ni`/`Ob1ni` define `NOINL=__declspec(noinline)` on the targets.

| case (targets) | base | Ox | OxBare | G5 | GB | G7 | Op | Oy- | Ob2 | Ob2ni | Ob1ni | Os | J | Oa | Ow | Oi- | Zp4 | Zp16 | noSSE | EHsc | GS |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| flags_asmfloor (1) | 1 | 1 | 1 | 1 | 1 | 1 | 1 | **0** | **0** | 1 | 1 | **0** | 1 | 1 | 1 | 1 | 1 | 1 | ERR | 1 | 1 |
| flags_ftol (3) | 3 | 3 | 3 | 3 | 3 | 3 | **2** | **0** | **0** | 3 | 3 | **2** | 3 | 3 | 3 | 3 | 3 | 3 | **2** | 3 | 3 |
| flags_loops (2) | 1 | 1 | 1 | 1 | 1 | **0** | 1 | 1 | 1 | 1 | 1 | **0** | **0** | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 |
| flags_memcpy (3) | 2 | 2 | 2 | 2 | 2 | **0** | 2 | 2 | **0** | 2 | 2 | **0** | 2 | **1** | **1** | ERR | 2 | 2 | 2 | 2 | 2 |
| flags_memset (1) | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | **0** | 1 | 1 | **0** | 1 | **0** | **0** | ERR | 1 | 1 | 1 | 1 | 1 |
| flags_pad (3) | 3 | 3 | 3 | 3 | 3 | **1** | ERR | **0** | **1** | 3 | 3 | **0** | 3 | 3 | 3 | ERR | 3 | 3 | **0** | 3 | 3 |
| flags_rng (1) | 1 | 1 | 1 | 1 | 1 | 1 | **0** | **0** | **0** | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 | 1 |
| flags_switch (2) | 2 | 2 | 2 | 2 | 2 | **1** | 2 | 2 | 2 | 2 | 2 | **0** | **1** | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 |
| flags_vec2 (2) | 2 | 2 | 2 | 2 | 2 | 2 | 2 | 2 | **0** | 2 | 2 | **0** | 2 | 2 | 2 | 2 | 2 | 2 | **0** | 2 | 2 |

ERR means the build failed to link:
- `/Op`, and also `/Za`, make `fabs` non-intrinsic, so `_fabs` is unresolved;
- `/Oi-` leaves `_fabs`, `_memset` and `_memcpy` unresolved;
- under `noSSE`, `flags_asmfloor`'s caller converts with `_ftol2` (`cvttss2si` needs SSE), which that case doesn't stub.

Each of these is itself evidence against the flag. The earlier cases (`case01`–`case08`) give
identical results under base, Ox, OxBare, G5, GB, G5+GB, Op, J, Oa and Ow; `/Oy-` breaks one
`case01` target and `case08`'s `CopyLocal`.

### What each flag does here, and the verdict

| Flag | Verdict | Evidence |
|---|---|---|
| `/O2` vs `/Ox` | **identical, so it doesn't matter** | `/O2` = `/Og /Oi /Ot /Oy /Ob2 /Gs /GF /Gy`; `/Ox` = the same without `/Gs /GF /Gy`. With `/GF /Gy` given, every case matches under both, and non-LTCG `/FAs` listings of all cases plus a 25-function synthetic corpus are identical (they're also identical to `/Og /Oi /Ot /Oy /Ob1 /GF /Gy`). `/Gs` (no size) doesn't change the probe threshold: a 0x1050-byte frame gets `__chkstk` under both, a 0x800-byte frame doesn't (scratch `probe.cpp`). The game probes large frames (19 calls to `__chkstk` at `0x244C10`, for example `0x134D0`: `mov eax,0x1054`), consistent with either. |
| `/Gy` (and hence `/O2`, or `/Ox /Gy`) | **needed** | Scratch ICF test: under `/GL`, two identical functions fold with `/OPT:ICF` only when built with `/Gy`. Without `/Gy`, LTCG also emits functions in **reverse** definition order. The game has ICF-folded functions (all empty functions share `0x20CD0`), and our layout notes assume definition order. Code bytes are unaffected (`OxBare` column). |
| `/GF` | assumed (sample default) | Without `/GF`, string literals aren't emitted as `??_C@` COMDATs, so duplicates aren't pooled. We haven't checked the XBE for duplicate literals yet. |
| `/G5`, `/G6`, `/GB` | **identical, so it doesn't matter** | Same results everywhere. Synthetic corpus listings are byte-identical with and without `/arch:SSE`. VC 7.1 even emits `cmov` under `/G5`. Only `/G7` differs: it breaks 6 targets. Keep `/G6` (sample default). |
| `/arch:SSE` | confirmed | Dropping it breaks 6 targets. Also enables `fcomip`/`fucomip` (39 + 1 sites in the game). |
| `/Op` | **ruled out** (3 source files) | `0x48760`: `/Op` adds `fstp [esp+4]; fld [esp]` to round `(float)u` before the multiply. `0x20CE0`: `fabs` stops being intrinsic. `0xF3170`: different folding. |
| `/Oy-` | **ruled out** | Breaks every function without an EBP frame. `0x4E300` uses EBP as a general register. |
| `/Os` (or `/O1`) | **ruled out** | Breaks 13 targets. |
| `/Oi-` | **ruled out** | Intrinsics are required: `fabs` (`0x20CE0`), `memset` (`0x5FF80`), `memcpy` (`0x2AEA0`). |
| `/Oa`, `/Ow` | **ruled out** | Change load/store ordering in `0x5FF80` and `0x190220`. |
| `/J` | **ruled out** | `0x17750` (`char` loop counter, `jl`) and `0x10FBC0` (`movsx` switch on `char`). 2,178 `movsx` in game code. |
| `/Ob1` vs `/Ob2` | **`/Ob1`** | Codegen is identical once targets are `noinline` (`Ob2ni` column). Without it, `/Ob2` inlines 12 targets. The game keeps tiny functions out of line even when they have **one** caller: `0x2DD80` (12 instructions, 1 caller), `0xBFAE0` (1 caller), `0x2AEA0` (1 caller). `/Ob2` + LTCG would inline those. |
| `/Zp` | not determined (`/Zp8` assumed) | `/Zp4` and `/Zp16` change none of the cases. Weak hint: if `CVec2` held a `double` (it probably doesn't), `/Zp4` would break `0x2DDC0` (scratch `flags_vec2_dbl`). |
| `/EHsc`, `/GS` | no effect on these functions | Leaf functions without destructors or buffers. `/GS` is already ruled out (cookie at `0x3C6F44` is never referenced). |
| `/Gd` | default (cdecl) | `0x175A00` (a `float` wrapper around `_CIacos`, called from RenderWare) is cdecl: `fld [esp+4]; call; ret`. |
| `/QIfist`, `/QIfdiv`, `/QI0f` | impossible | `cl` rejects them together with `/arch:SSE` (D2016). The game calls `_ftol2` 213 times, so it has no `/QIfist`. |

### Different flags per file?

There's no evidence of it. The 17 functions come from at least 10 separate regions of game code
(`0x17xxx`, `0x19xxx`, `0x1Axxx`, `0x20xxx`, `0x2Axxx`, `0x2Dxxx`, `0x48xxx`, `0x4Exxx`, `0x5Fxxx`,
`0xBFxxx`, `0xF3xxx`, `0x10Fxxx`, `0x190xxx`), and all match under the one base set. The flags most
likely to vary per file (`/Op`, `/Oy-`, `/Os`) are each ruled out in at least three distinct
regions. The suspected non-aligned "island" at `0x6CDA8`–`0x6D41E` is a set of `switch` arms
(`sub ecx,0; je; dec ecx; je …`, each ending `pop edi/esi/ebx; mov esp,ebp; pop ebp; ret 0x10`)
that Ghidra split into fake functions. They belong to the function before them.

## Why the game has x87 code

All counts are over game code (`0x11000`–`0x1CF05E`), disassembled per function from
`build/map/functions.csv`.

| Source | Count | Shape | Example |
|---|---|---|---|
| Inline-asm `Abs` | 277 of 280 `fabs` | `movss [esp],xmm0; fld [esp]; fabs; fstp [esp]; movss xmmN,[esp]` | `0x19FB0`, `0x20DB0`, `0x11FB0` (two `fabs` of the same value, not CSE'd) |
| Inline-asm `Sin`/`Cos` | 53 `fsin`, 60 `fcos` | `fld [slot]; fsin; fstp [x]; fld [slot]; fcos; fstp [y]` (the same slot is loaded twice) | `0x11900` |
| Inline-asm `atan2` | 52 `fpatan` | `fld y; fld x; fpatan; fstp r` | `0xBFAE0` |
| Inline-asm `tan`, `floor` | 6 `fptan`; 5 `fist` | | `0x1AF40` |
| Intrinsic `fabs` on a value already in x87 | 3 | `fild; fabs; fld k; fucomip` | `0x20CE0` |
| float → **unsigned** conversion | 213 `_ftol2` calls | the expression is computed on x87, then `call 0x244DF0` | `0xF3170`, `0xF31B0` |
| unsigned → float | | `fild; jge; fadd [2^32]` | `0x48760` |
| `double` maths and CRT calls | | `fld; fmul; fstp qword; call ceil/floor (0x243373); call _ftol2` | `0xA59A0` |
| CRT "intrinsic-argument" helpers | | `fld [esp+4]; call _CIacos (0x2574B0)` | `0x175A00` |
| x87 compares of x87 values | 39 `fcompi`, 1 `fucompi` | | `0x10D490` |

None of these needs `/Op`, and `/Op` actively breaks two of them.

## New matching rules of thumb

Each rule cites its evidence case (in `research/phase1/harness/flags/` unless stated otherwise).

### Floating point

1. **The game's float abs is inline asm, not `fabsf`.** The game's pattern is: spill to a stack
   slot, `fld/fabs/fstp` on the slot, reload into SSE, compare in SSE (`comiss`). This is
   exactly what this produces:
   ```cpp
   inline float Abs(float x)
   {
       __asm fld x        // each __asm statement runs to the end of its line,
       __asm fabs         // so they can't share a line with the closing brace
       __asm fstp x
       return x;
   }
   ```
   `fabsf()`/`fabs()` instead compile to an x87 compare (`fcomip`) and pull the *whole
   surrounding expression* onto x87. Even a product `a*b` feeding it becomes `fld; fmul`. No flag
   changed that; we tried about 20 extra flags, including `/Op-`, `/Za` and `/Og-`. The asm
   version also explains why two `fabs` of one value are never merged (`0x11FB0`): asm is opaque.
   Treat every `fld/fsin/fcos/fpatan/fptan/fist … fstp [slot]` sandwich as a call to an inline
   asm helper. Evidence: `flags_pad` (`0x19FB0`, `0x20DB0`), `flags_variants`
   (`NearZeroIntrinsic` doesn't match, `NearZeroAsm` matches), `flags_ftol` (`0xBFAE0`),
   `flags_asmfloor` (`0x1AF40`).
2. **VC 7.1 inlines functions that contain `__asm`, and uses no EBP frame for them** under these
   flags. Locals and parameters are addressed off ESP (`0x19FB0`, `0x1AF40`). The asm takes the
   parameter's address, so that parameter is passed on the stack (`0xBFAE0`, `0x1AF40`), as with the
   "taking a parameter's address keeps it on the stack" rule in `ltcg-matching.md` (case 08).
3. **float → integer: the destination's signedness picks the instruction.**
   - A conversion to a signed type uses `cvttss2si` (359 sites).
   - A conversion to an **unsigned** type, including an `unsigned short` field, goes through x87
     and `_ftol2` (`0x244DF0`), and the multiplications feeding it move to x87 too.

   Only the final destination type matters: `(short)(x*k)` stored into an `unsigned short`
   field still uses `_ftol2`. Evidence: `flags_ftol`, and `flags_variants`
   (`ScaleSigned` on a `short` field doesn't match, `ScaleUnsigned` matches).
4. **unsigned → float uses `fild` + `fadd [4294967296.0f]`**, and the value stays on x87. A
   function whose result comes from that path returns in **ST0**, not XMM0, and its callers
   continue on x87 (`fmul [k]; fstp`). Evidence: `flags_rng` (`0x48760`; its callers at
   `0x10CFAE`, `0x1217CF`).
5. **Constant multiplies in one expression get folded; separate statements keep them apart.**
   `a * (1.0f/180.0f) * 65535.0f` becomes a single `fmul` by 182.04, even with `/Op`, and even
   when `65535.0f` is an `extern const` (LTCG folds it). Writing `float t = a * (1.0f/180.0f);`
   and then `t * 65535.0f` keeps both multiplies, as in the original. Evidence: `flags_ftol`, and
   `flags_variants` (`AnglesOneExpr` doesn't match, `AnglesSplit` matches).
6. **Float literal width is preserved.** A `double` literal stays a `qword` constant even when it
   is exactly representable as a float. So a `dword` constant in the binary means a float
   literal in the source (scratch `flags_ftol_try`, variant S3).

### Structs, frames and LTCG conventions

7. **VC 7.1 has no NRVO.**
   - `T r; r.x = …; r.y = …; return r;` builds a local and copies it to the return slot (an
     8-byte struct goes through two integer registers).
   - `return T(a, b);` writes straight into the return slot.

   Evidence: `flags_vec2`, and `flags_variants` (`CVec2U` doesn't match, `CVec2A` matches).
8. **An EBP frame with no `and esp` and no inline asm means an 8-aligned local.** The struct is
   `__declspec(align(8))`, or contains an `__m64`, or a `double` under `/Zp8`. All three match
   `0x2DDC0`/`0x2DD80`. The caller `0x51970` uses MMX (`por`, `movd`, `emms`), so `CVec2` may
   well be a union with `__m64`. Without 8-alignment the same code uses ESP addressing
   (`flags_variants` `CVec2N`).
9. **Whether such a function also emits `and esp,-8` depends on its call sites.** In
   `flags_vec2`, with two `p - v * s` chains like the original caller, there's no `and esp`
   (matches). With a single call site, or the result stored straight to a global, VC adds
   `and esp,-8` even though the caller's own frame is aligned (scratch `flags_al1`–`flags_al4`,
   `flags_vec2b`). We haven't pinned down the mechanism. **Rule:** if the original has an EBP
   frame without `and esp`, model the call sites closely, with at least two.
10. **LTCG can pass `this` on the stack.** `0x2DD80` takes `this` as a stack argument
    (`mov edx,[ebp+8]`), its operand in ECX and the return slot in EAX. A plain member
    `operator-` reproduces it (`flags_vec2`).
11. **The register LTCG gives a parameter depends on what the callee's callees clobber.** As a
    stand-in for `0x190220`, a function whose callee leaves ECX alone got `this` in ECX. Once it
    called a function that uses ECX/EDX (`CLock::TryAcquire`, ECX/EDX convention), it got `this`
    in **ESI** like the original. LTCG does interprocedural register allocation, so **stand-in
    callees must reproduce the register usage of the real callees**, not just their signatures.
    Evidence: `flags_memcpy`.
12. **Load order reveals source order, because loads don't move above stores.**
    - MSVC has no type-based alias analysis, so a load through a pointer can't be hoisted over a
      store to a global or member.
    - Stores to distinct known addresses can still be sunk.

    So when the original loads a value early but stores it late, the source assigned it early.
    Two examples:
    - `0x5FF80`: `s.f0c = d->b;` written before the three zero stores. The store is emitted after
      them.
    - `0x190220`: `int limit = lock.limit;` read into a local before the member stores.

    Evidence: `flags_memset`, `flags_memcpy`.
13. **An `a + b` whose operands load in the wrong order is fixed by computing into a local**
    (`unsigned e = base + size; end = e; if (e > hw) hw = e;`). Evidence: `flags_memcpy`.

### Integers, switches and chars

14. **The jump-table range shows which cases were written out.** VC drops cases whose body equals
    `default:` from the table.
    - `0x10FBC0`'s table covers 0..7, with 5..7 sharing the out-of-range target. So the source
      lists `case 5: case 6: case 7: return 6;` **without** a `default:` and ends with
      `return 6;`.
    - With `default: return 6;` the table shrinks to 0..4.

    Evidence: `flags_switch`, and `flags_variants` (`CatDefault` doesn't match, `CatListed`
    matches).
15. **A byte index table plus a small jump table means sparse cases sharing a few bodies**
    (`0x173D0`: cases 4, 5/6/10, default). The pattern of `mov eax,imm; mov ecx,imm` followed by
    16-bit stores in every arm comes from **int locals assigned in the switch and stored once
    after it**. The compiler tail-duplicates the stores into each arm. Evidence: `flags_switch`.
16. **`movsx; sub; neg; sbb; and; add` vs `cmp dl,al; setne; lea`.**
    - Comparing a `char` field with a `char` global that was **first read into an `int` local**
      gives the integer `sub/neg/sbb` select, and the global is loaded before the `switch`.
    - Comparing the two `char`s directly gives a byte compare with `setne`.

    Evidence: `flags_switch` and scratch `flags_cat_try`.
17. **Plain `char` is signed in this codebase** (no `/J`). `char` loop counters compile to
    `inc cl; cmp cl,N; jl`, and indexing with a `char` uses `movsx` (`0x17750`).
18. **Nested inline getters decide XMM register numbers.** `0x20CE0` needs
    `Get(i)` (with an `if (i >= 0 && i < 28) return button[i]; return 0.0f;` fallback) and then
    `Down(i) { return Get(i) > kThreshold; }`. A single combined predicate swaps XMM0 and XMM1.
    This extends the case 07 rule. Evidence: `flags_pad`, scratch `flags_btn_try`.
19. **`memset`/`memcpy` with `/Oi`.**
    - Constant size gives `rep stosd`/`rep movsd` with an immediate count.
    - Struct assignment gives `rep movsd`.
    - A variable `memcpy` gives `mov eax,ecx; shr ecx,2; rep movsd; mov ecx,eax; and ecx,3; rep movsb`.

    Fields cleared by the `memset` and then explicitly zeroed again keep their stores
    (`0x5FF80`).
20. **`bool f() { if (c) return true; return false; }` gives `mov al,1`; `return c;` gives
    `mov eax,1`** when the caller tests AL. This confirms case 01/02 for float compares too
    (scratch `flags_abs_try`, V1 vs V2).

## Harness notes and tool proposals

These are proposals only: `tools/` was left unchanged.

- **Run many flag sets.** `research/phase1/harness/flags/run_matrix.py` copies the case to a temp
  file named `<case>__<key>.cpp` so builds don't collide in `build/harness/<case>/`. A
  `--outdir`/`--tag` option on `harness.py` (or folding the matrix into `harness.py --matrix`)
  would be cleaner.
- **Dump a non-target function.** To see what LTCG did to a stand-in callee or a caller (for
  example `and esp` in a caller), we read the DLL with `harness.pe_text`/`map_symbols` by hand.
  Proposal: `harness.py --dump <symbol-substring>`.
- **Extra objects.** CRT helpers like `_ftol2` have to be stubbed inside the case
  (`extern "C" __declspec(naked) void _ftol2() { __asm ret }`), because the harness links with
  `/NODEFAULTLIB`. A `// LINKOBJ` or `// EXTRA_SOURCE file.c` directive (built without `/GL`)
  would allow realistic CRT stubs and genuinely separate translation units. That would let us
  test cross-TU constant folding (rule 5) and per-TU inlining.
- **Expected failures.** A `// VARIANT` marker, so that variant files like `flags_variants.cpp`
  can exit 0 when the designated variants match.

## Scratch experiments referenced above

These are in the session scratchpad, not kept. They're easy to recreate from the descriptions.

- `probe.cpp`: `/O2` vs `/Ox` vs `/Gs` vs `/Gs0` stack probes.
- `corpus.cpp`: 25 small functions compiled with `/FAs` under `/G5 /G6 /GB /G7`, with and
  without `/arch:SSE`, plus `/O2` vs `/Ox` variants.
- `cmov.cpp`: `cmov` emission is the same for `/G5` and `/G6`.
- `icf.cpp`: `/OPT:ICF` folding and function order with and without `/Gy` and `/GF` under `/GL`.
- `flags_abs_try*.cpp`: about 15 `fabs` shapes (intrinsic, casts, templates, references,
  `volatile`) plus about 20 extra flags. Only the inline-asm helper matches.
- `flags_btn_try.cpp`, `flags_cat_try.cpp`, `flags_ftol_try.cpp`, `flags_memcpy_try.cpp`,
  `flags_loops_try.cpp`, `flags_al*.cpp`, `flags_vec2{b,c,_m64,_dbl}.cpp`: the variant searches
  summarised in the rules.

## Open questions

- When does LTCG keep a small argument on the stack rather than in a register? (`0x4E300`;
  case 01's `Set2f0` is another stack example.)
- What makes an aligned by-value function drop `and esp,-8` (rule 9)?
- Why the original loads `memcpy`'s source before its destination (`0x2AEA0`). It might be a
  different helper, such as an inline wrapper with reversed parameters, or a quirk of the
  caller's state.
- `/GF`: check the XBE for duplicate string literals.
- `/Zp`: find a struct with a `double` or `__int64` after a 4-byte member to confirm `/Zp8`.

## Proposed `config/symbols.csv` rows

These weren't added here. All are `matched` via `research/phase1/harness/flags/`, and all
names are placeholders:

```
0x00048760,CRandom::Float,func,"this=eax ret=st0",matched,flags_rng,"2-word additive RNG; (float)(unsigned)a * g_randScale(0x54F46C)"
0x00019FB0,IsNearZero,func,"v=xmm0 ret=al",matched,flags_pad,"Abs(v) <= 1/65536 via inline-asm Abs"
0x00020DB0,CPad::AxisA0,func,"this=ecx ret=xmm0",matched,flags_pad,"pad axis at dev+0xA0; activity time 0x4AE200; clamp 1"
0x00020CE0,CPad::AnyButton,func,"this=eax ret=al",matched,flags_pad,"28 buttons at dev+0x44, threshold 0.15 (0x384A80)"
0x000F3170,CSprite::SetAngles,func,"this=esi stack2 callee-pop",matched,flags_ftol,"deg -> u16 at +0x2C/+0x2E"
0x000F31B0,CSprite::SetScale,func,"this=esi stack2 callee-pop",matched,flags_ftol,"[0,1] -> u16 at +0x30/+0x32"
0x000BFAE0,AtanDeg,func,"x=stack ret=xmm0",matched,flags_ftol,"inline-asm fpatan * 180/pi"
0x0002DDC0,CVec2::operator*,func,"this=ecx s=xmm0 ret=eax",matched,flags_vec2,"align(8) vec2, EBP frame"
0x0002DD80,CVec2::operator-,func,"this=stack o=ecx ret=eax callee-pop",matched,flags_vec2,
0x000173D0,UpdateNumberSeparators,func,,matched,flags_switch,"language 0x45B9BC -> separators 0x3F7B00/0x3F7B04"
0x0010FBC0,CEntity::Category,func,"this=ecx",matched,flags_switch,"indexes 7x7 bool table 0x39AE50"
0x0005FF80,CreateTracker,func,"desc=edx ret=eax",matched,flags_memset,"returns global 0x4D4290"
0x0002AEA0,ReceiveSnapshot,func,,guess,flags_memcpy,"near match: src/dst load order"
0x00190220,CSnapshotBuffer::Prepare,func,"this=esi ret=al",matched,flags_memcpy,"buffer global 0x64B288"
0x00017750,CInput::ActivePadsConnected,func,"this=edx ret=al",matched,flags_loops,"CInput global 0x4AE20C, pads at +0x518 stride 0x188"
0x0004E300,CMeshPart::SetHidden,func,"this=edi stack1 callee-pop",guess,flags_loops,"not matched: convention"
0x0001AF40,FloorF,func,"x=stack ret=xmm0",matched,flags_asmfloor,"whole-body inline asm"
0x00244DF0,_ftol2,func,"x=st0 ret=edx:eax",likely,disasm,"VC 7.1 CRT; 213 game call sites"
0x00244C10,_chkstk,func,"size=eax",likely,disasm,"19 game call sites, e.g. 0x134D0"
0x002574B0,_CIacos,func,"x=st0",likely,disasm,"fld1/fsqrt/fpatan body"
0x00243373,ceil_or_floor,func,cdecl,guess,disasm,"CRT double rounding; called from 0xA59A0"
```
