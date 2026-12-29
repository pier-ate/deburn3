# Matching notes: src/render/carmeshdraw.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#include "core/assign.h"`
AssignRef (esc631)

## 0x000313A0 BlurSlotSet

FUNCTION: 0x000313a0
Queues `id` once on the list of slot `slot` and records its value.
h1f: `extern inline`: a COMDAT in the game (its callers in render/lensflare reload ECX = 0).

## 0x000313E0 BuildBlurMatrix

`irradiance.f[15] = krIrradianceC4 * L[0] - krIrradianceC5 * L[6];`
(q37x) the header's constants by name: final-link.md "q37x"

## 0x000315C0 SetBlurGeometry

FUNCTION: 0x000315c0
(f42b 54 -> MATCH: the result is first copied into a second CMatrix `t = *p` (four loads whose stores to t die
later, which pins the loads ascending and ahead of every multiply), the rows are scaled 3..0 into CVec4 values
with the by-value `operator*(float)` (not `*=` in place: 34) and written to m row by row at the end. History:
the game loads all four rows of the 0x313E0 result into XMM0-3 before any scale and stores them back ascending; ours copies and scales row by row (store after each load); scale is re-stored per use to a temp in both; tried: CMatrix-returning stand-in (slot pushed), pointer stand-in with m=*p / in-place p->row, descending row order (77), copy into temp t then m=t (98), CVec4 row locals (223), ascending row order after m=*p (57, best); suspect: copy-assign scheduling of the CMatrix operator=; best score 57; now 54 (drift); esc341 tried: CMatrix by value into a scaling inline (C2719: aligned parameter), inline with a CMatrix copy and row *= (148, rep movsd), __m128 r[4] loops (87, array stays in memory); class: our single-use row loads are forward-substituted to their multiplies, the game's are not)
Sets up the blur geometry: the shader constant block at c0x60 is the source's matrix scaled by
`scale`, and the object's two vertex buffers are bound to streams 0 and 1.

## 0x00031690 SetupModelBlur

0x0034C750 `?DestroyResource@D3D@@YGXPAUD3DResource@@@Z` in d3d8ltcg.lib (resource in EDI under LTCG), declared by
its library name so that the whole-program link binds it (f41b / f41c: a plain `D3D_DestroyResource` stays
unresolved there, an opaque cdecl call).

## 0x00031800 ResetBlurDeviceState

`char *device = (char *)D3D__pDevice;`
0x0035FB48 (b4x: the library's own name, one object)

## 0x00031AB0 DrawPart

(esc107: 42 -> 32: the pass-mask test is `(part->mask & (unsigned)arg) & 0xFC` with no byte casts, so the mask
stays in AX from the `& 2` test (game `mov cl,al`); ours still does the AND in ECX/dword (game CL/byte; byte casts
on either side re-read the byte: 77-78). f.x/f.y = 1.0f before the if (58) fixes the XMM ties below but moves
the stores to the top; `float one`, one-expression f.w (56), f.z = d in the arms (73) are worse; best score 32)
FUNCTION: 0x00031ab0 (MATCH, l3b 21 -> 0: `r = part ? one / d : one / d` in both arms, a ternary with equal arms. h2f: 219 climber builds over statement order and expression forms, none under 21. regalloc; stack slots now = game (f.w stored inside each arm, g/env block-scoped, LightDraw arg is the low word of f10: movzx); round 30: the arm-1 store at 0x31C48 is e.w (PS c14.a); left: XMM ties in 1/(1-a)*0.25*b (game 1.0=XMM2, d=XMM1, result XMM0; ours 1.0=XMM1, d=XMM0, result XMM2), mask copy `mov cl,al` (ours re-reads [ebx+0x18]), arm-1 tune pointer reuses ESI; tried: shader handles via g_graphicsManager vs gm, arm order, mask local (worse, before slot fix), local declaration orders, g at function scope, split 1/d*0.25*b (before slot fix); suspect: one-expression `f.w = 1.0f/d*0.25f*b` or a mask local now that slots match; best score 42; esc298: f stored x, y, z in source order (the game's store order; the stack-slot row goes, 21 = 16 regalloc + 5 operand, all the 1.0/d/result XMM rotation: game one=XMM2, d=XMM1, result XMM0); tried: one-expression f.w (44), `one` declared before d (21), literal 1.0f instead of `one` (21); f5c: 35 more forms, the XMM rotation is insensitive to names and scopes: all 21: f.x/f.y/f.z stored at the end of each arm (shared or block-local one/d, literals, z first), one float shared by x and the f.w chain (function scope, declared first or last, e.w through it too), `r = one; r /= d; r *= 0.25f`, `d = one; d -= a`, a/b read into locals, w as a variable, d before one, join order z,x,y / y,x,z, literal 1.0f at the join; f.z alone stored in each arm 19 (not the game's store place, not kept); worse: `0.25f * (one / d) * b` 29, d computed after r 58, `d = a` with `f.z = one - d` at the join 38, f.x/f.y right after `one` 49, members only (`f.z = 1 - a; f.w = 1 / f.z * ..`) 68. Note: the game's env copy uses f's slot ([esp+0x10]), which the block scope reproduces)
f38m (21 holds, 14 more forms): the XMM picks read as source order one XMM1 (XMM0 holds x / the v copy), d XMM0,
r XMM2 in ours against r XMM0, d XMM1, one XMM2 in the game. Moving the v copy behind `one` / d / r / q / f.w
in both arms 32-65 (the copy takes XMM2 and its store moves; d still XMM0), `e.w = x` at six later places 21-46,
`one` before i 21, d before the v copy 37. What keeps XMM0 busy at d's definition in the game is open.
Draws one part of a blur set: binds its texture, picks the pixel shader and constants by the part's pass mask
(gm and part on the stack, arg = the pass mask being drawn; ret 0xC).

## 0x00031E70 DrawBlurPartsSkinned

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
