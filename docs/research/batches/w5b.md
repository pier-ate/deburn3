# w5b: render/render_023.cpp (DrawScreenBlur2 0x474D0, backup DrawScreenBlur 0x461C0)

Harness: `src/render/render_023.cpp` + `harness/render/render_023.{drv,d3d,rw,blur,crt.nogl}.cpp` (no harness file changed).
tools/tuscore before/after: 0 lost, 0 gained (SetScreenBlurStates 0x45EE0 stays MATCH).

| va | size | status | before -> after | note |
|---|---|---|---|---|
| 0x474D0 DrawScreenBlur2 | 3007 | NONMATCHING | 524 -> 398 | insn count now equals the game (615 vs 615) |
| 0x461C0 DrawScreenBlur | 4877 | NONMATCHING | 1556 -> 1329 | clamped taps stored as scalars straight into the vertex |
| 0x45EE0 SetScreenBlurStates | | MATCH | 0 | unchanged |

## 0x474D0 block map (game asm vs source)

1. prologue: `k = pow(-1.1f, 3.0)` (x87 call, double kept in [esp+0x60]); p[8]*255 -> _ftol2 -> `<< 24` (esi);
   hw/hh = gm+0x4F8/0x4FC halved (cdq/sub/sar) as floats in [0x58]/[0x48]; s = p[6], p[7] int-copied to [0x40]/[0x44];
   c = p[4]*hw, p[5]*hh both mulss before the stores to [0x70]/[0x74].
2. four unrolled taps (SetBlurTap): each does s.x/s.y = pow(s, k) (two calls, fstp [0x40]/[0x44]) then four corners
   `c - (c - corner) * s` through CVec2 operators (SSE subss, x87 fmul, int copy-outs) stored to v[0..3].t[i].
3. safe rect: ym = gm+0x9B8 (fild, stays on the x87 stack), left = gm+0x9B0, top = (DWORD)gm+0x604 + ym,
   right = gm+0x3BC - gm+0x9B4, bottom = (DWORD)gm+0x60C - ym; vertices 0 and 1 are written (x/y/z=0/rhw=1/diffuse)
   before bottom is computed.
4. RwXbSetRenderState 0x3E/0x3F, RwXbSetPixelShader(+0x478), two stack PS constants, RestoreBackBuffer, four
   stage textures = gm+0x8A8, RwXbDrawWithState(8, 4, v, 0x34), SetPlainTexturedPassStates.

## What changed (score after each)

1. **Vertex 0/1 stores before `bottom`** (524 -> 419). The draft computed the whole safe rect (as an array via
   `Mvp_BlurSafeRect`) and then wrote all four vertices. The game stores v[0] and v[1] (which only need left/top/right)
   before the H fild/`bottom` is formed. With the draft's order VC kept `ym` as a *spilled float* (`fild; fstp [esp+0x48]`
   .. `fadd [esp+0x48]` / `fsub [esp+0x48]`, three x87 values live); in the game order `ym` stays in st(1) and the
   pairs `fadd st(1)` / `fsub st(1)` appear (`fst [y0]; fstp [y0']` pops before H is loaded). Stack-slot rows 33 -> 4,
   instruction count 620 -> 615 = the game's. The scalars are now named locals (ym, left, top, right, bottom); the
   `Mvp_BlurSafeRect` had no other user and is deleted.
2. **`c` built as `CVec2 c(p[4], p[5]); c.x *= hw; c.y *= hh;`** (419 -> 398): the game does both mulss before storing
   either (same form 0x461C0 already used).

## Tried and rejected (score vs 398)

| variant | score |
|---|---|
| diffuse (p[8]*255) before hw/hh in source | 456 (ftol2 call then comes right after the fmul; the game delays it past the hw/hh code, which keeps k on the x87 stack under the product) |
| `s = CVec2(pow(sx), pow(sy))` as one constructor | 821 |
| scalar stores `v[k].t[i][0] = a.x; ...[1] = a.y` in SetBlurTap | 1098 (the CVec2 int copy-out is the game's form here) |
| ym/left loads moved before the 4th tap | 462 |
| c as `CVec2 c; c.x = ..; c.y = ..` / `s(p[6], p[7])` vs `*(CVec2*)&p[6]` | 419 (no change; s ctor kept) |
| rect as `float ym` locals inside the old all-four-vertices-last order | 524 (no change: the order of the vertex stores is the lever) |

## What is left in 0x474D0 (398: 116 moved, 43 operand, 5 extra, 4 regalloc, 4 missing, 3 stack-slot)

All remaining rows are one scheduling pattern repeated per tap, plus the rect tail:
- **Late x87 spills.** The game leaves a call result on the x87 stack and stores it only when the next x87/SSE chain needs
  the slot: k's `fstp qword [esp+0x60]` comes after `call _ftol2` (k lives under `p[8]*255`), and each tap's
  `fstp dword [esp+0x44]` (s.y after the second pow) comes after the `movss xmm0,[0x70]` / xmm1 / xmm3 loads and the
  int copy of c.x, right before `fld [0x38]`. Ours stores both immediately after the call. `diffuse` first and the
  ctor form of `s` both made it worse (above); the permuter's best variants only reached 351-359 through a bogus
  `float tmp2 = p[6]; CVec2 s = *(CVec2 *)&tmp2;` (reads s.y out of bounds) and were not applied.
- the last tap's four t[3] stores and the rect loads (`fild [0x9B8]`, `cvtsi2ss [0x9B0]`, `fild [0x604]`) sit
  earlier in the game, inside the tap-4 tail; pulling the loads up in source made it worse (462).

## 0x461C0 (backup): 1556 -> 1329

The clamp stage wrote the clamped corner back into the CVec2 temporaries (`a.x = MaxF(a.x, l)` ..) and then copied each
CVec2 into the vertex through integer registers. The game stores every clamped value with a plain `movss [vertex.t], xmm0`
straight after the MaxF/MinF inline-asm temp (`movss [0x2c],xmm0; movss xmm0,[0x2c]; movss [0xe8],xmm0`).
`SetClampedBlurTap` now does `v[k].t[i][0] = MaxF(a.x, l); v[k].t[i][1] = MaxF(a.y, t)` per corner (1556 -> 1329).
Our instruction count dropped from 861 to 797 (game 893): the game still has about 96 more int/xmm copies in the early taps
(register choice: the game keeps left in xmm6, s.x/s.y in xmm7/xmm4 across the whole first tap and loads `c.x - left`
from registers, ours reloads them from the rect stack slots). Not pursued further.

## Behaviour fixes
None (all changes reorder or re-express the same arithmetic; the rect values and the vertex contents are unchanged).

## Merge items
None (no shared header or harness file touched).

## New rules (for the rules owners)
- Vertex/array stores are a scheduling lever for x87 pressure: write the vertices that only need the first operands before
  computing the later operands (0x474D0: v[0], v[1] before `bottom`; 524 -> 419). Computing the whole rect first made VC
  spill a `fild` value through a stack float and raise the live x87 depth to 3.
- A game x87 value defined by a call that is stored *later* than ours (k after `_ftol2`, s.y after the loads) is not
  fixed by the usual source reorders (statement order of the independent loads, ctor vs two stores, temps): treat it as a
  residual scheduling difference after the block structure matches (all 4 tap copies, 615/615 insns).

## Files changed
- src/render/render_023.cpp (DrawScreenBlur2 body, SetClampedBlurTap clamp stores)
