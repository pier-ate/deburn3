# w4a: render/water.cpp (RenderBloom 0x3E520, backup FeViewPassB 0x41EC0)

Harness: `src/render/water.cpp` + `harness/render/water.drv.cpp` + the other `harness/render/water.*.cpp`.
tools/tuscore before/after: 0 lost.

| va | size | status | before -> after | note |
|---|---|---|---|---|
| 0x3E520 RenderBloom | 0x14F6 | MATCH (harness) | 623 -> 0 | see below |
| 0x3DA90 CompositeView | | NONMATCHING | 999 -> 990 | side effect of the harness Begin store order |
| 0x41EC0 FeViewPassB | | NONMATCHING | 877 -> 858 | geometry computed inside each branch; SSE schedule remains |

## RenderBloom: what the diff really was

The old diff (623) looked like a regalloc problem ("register-shifted", note blamed gm in EBX). It was one wrong
convention plus frame layout, and the rest of the function was already structurally right (1320 vs 1330 insns).

Block map (all three passes were already right): pass 1 = 4 scissor conversions + SetRenderTarget(0x34CBF0) +
SetScissors(0x34E1B0) + the RwXb state-cache chains + SetPixelShaderConstant(1, threshold, 1) + Begin + 3
BloomVert4 + End(0x350320 out of line); pass 2 = same with PS +0x49C, c[0..3] constants, quarter-size scissor;
pass 3 = VS +0x490/PS +0x4A0, SetRenderTargetFast(0x34CEF0), 4 SetTexture, noTrail blend states, constants, 3
BloomVert3, End, state resets, final SetRenderTarget(+0x868 depth).

Causes, in the order they were found (score after each):
1. **Harness stand-in `D3DDevice_SetRenderTargetFast` (0x34CEF0) had the wrong convention.** The game calls it
   with `push surface; xor ebx,ebx; call` (ret 4): the 2nd XDK parameter (pNewZStencil = NULL) is in EBX and the
   Flags parameter is gone. Our stand-in kept three stack arguments (`push 0; push 0; push esi`), which also changed
   everything the game keeps in EBX (noTrail in `bl`, edi = 1, ...). Fix: harness/render/water.bloom.cpp: the
   stand-in uses `z` (a pointer, deref after the loops, `[ebx]` / `[ebx+0x14]`), has the two-int-locals loop
   recipe in it and no use of `flags`. Dead third parameter then disappears (ret 4). It only arrived in EBX
   after step 2.
2. **EBX param under a 16-class caller (R11).** RenderBloom had `CVec4 threshold; CVec4 c[4]`, which moved the
   callee's EBX param to the stack (623 -> 178 together with 1). The game's locals are plain floats: `float
   threshold[4]; float c[16]`; the game frame is still `and esp,-16` (the aligned frame comes from a deleted
   16-byte object in a call-free `__forceinline` helper, `BloomAlignFrame()` with `CONV_ALIGN16_OBJ()`).
3. `threshold.w` and every `c[n].w` of pass 2 are never written in the game (stale/uninitialised, passed to
   SetPixelShaderConstant); the old draft wrote 0 to them (behaviour fix, 178 -> 166). Pass 3 writes x, y, z of
   c[0..2] only; c[3] keeps pass 2's 0.18 (same array).
4. BloomRect: the game keeps x1 and y1 in int locals (`mov [esp+0x14],eax` + `fiadd [esp+0x14]`) instead of
   reading them back from the rect (166 -> 114).
5. Constants written per vector in ascending component order (`BloomFill3`), not by a chain `a = b = c` (right to
   left) or a 3-iteration loop (166 -> 32 together with the previous).
6. Frame order threshold 0x20 / rect 0x30 / constants 0x40: separate locals ignore declaration order (tried
   r/thr/c, thr/r/c, thr/c/r, c/r/thr: r always lowest). One local struct `{ threshold[4]; D3DRECT r; c[16]; }` gives
   the game's layout (32 -> 18).
7. Last 6 operand rows: the inline `D3DDevice_Begin` stores `dev->push = p + 2` before `dev->stateFlags |= 0x800`
   (game: `mov [esi],eax; mov [esi+8],edx`). The shared stand-in (harness/render/d3d.standins.cpp) has the reverse;
   harness/render/water.d3d.cpp now renames the shared one and defines its own (extern "C" __forceinline, same
   pattern as its SetVertexData2f) (18 -> 0).

## FeViewPassB 0x41EC0 (backup): 877 -> 858, still NONMATCHING

Structural finding (kept): the game does NOT compute the vertex geometry once before the one-quad test. Only dx, q1..q3,
h1..h3, hw/hh/hm (and diffuse, mu, mv) are common; each branch computes its own x0/y0/x1/y1 (safe-area loads, `vpY`,
`vpH`), iu/u0/u1, iv/vB, K and lx*/rx* (the two-quad path redoes `cvtsi2ss [safeAreaTop]`, `1/mu`, ... after the `je`).
Moving those locals into the two branches took ours from 440 to 500 instructions (game 503) and 877 -> 858.
`hw = (float)w2` as a local vs per-use: same score (858). What is left is the SSE schedule/spill order: the game
rematerialises `cvtsi2ss xmm,edi` after the _ftol2 call in the one-quad path but reloads [esp+0x5c] in the two-quad
path (a spill/remat mix we do not reproduce), frame 0x2ec vs 0x2dc, the vertex stores interleave with the tap maths.
A 200 s permuter run (6 jobs, no --apply) reached 821 with reorder_decls/inline_local/introduce_temp variants: not
plausible source, not applied. Next step if anyone continues: look at the single `hw` spill/remat decision and the
0x10-byte frame difference (probably one more 16-byte vertex-block-sized local in the game).

## Behaviour fixes
- RenderBloom no longer writes `threshold.w` / `c[1..3].w` (pass 2) = 0; the game leaves them unwritten. PS constant
  w components are therefore garbage in the game as well; if a PC port ever shows a bloom difference, give them
  defined values.

## Merge items
- harness/render/d3d.standins.cpp (shared): D3DDevice_Begin stores `stateFlags |= 0x800` before `push = p + 2`;
  every game function that expands Begin inline (0x3DA90, 0x3E520 at least) stores them the other way round.
  Switching the shared stand-in is likely a gain for other TUs; not tried here (other TUs' harness).
- include/render/graphicsmgr.h: nothing new.

## New matching rules (for the rules owners)
- A stand-in's convention is only as good as its *body*: a harness stand-in for a library function that takes an EBX
  parameter must (a) use the parameter as a pointer after an opaque loop (two int locals), (b) not use the dead
  parameters (they disappear: ret 4 instead of ret 12), and (c) be called from a caller with NO 16-class local in its own
  body (R11), otherwise it silently keeps all parameters on the stack and every callee-saved register of the caller shifts
  (RenderBloom 623 -> 178 from this alone; the diff looked like pure regalloc).
- Frame order of separate locals ignored declaration order in 4 tried permutations; putting them in one local struct
  gives declaration order (RenderBloom threshold/rect/constants, 32 -> 18).
- A game `and esp,-16` frame with only plain float locals: add `CONV_ALIGN16_OBJ()` in a call-free `__forceinline`
  helper called from the body (water.cpp BloomAlignFrame).
- A constant-vector fill that the game writes `x, y, z` ascending is a per-component statement sequence; a chain
  `a[0] = a[1] = a[2] = v` stores right to left, a 3-iteration loop interleaves vectors.
- A MATCH function's `mov [e],..` order inside an inline D3DDevice_Begin: push pointer first, then stateFlags `|= 0x800`.

## Files changed
- src/render/water.cpp (RenderBloom, BloomAlignFrame, BloomFill3, BloomRect)
- harness/render/water.bloom.cpp (SetRenderTargetFast stand-in)
- harness/render/water.d3d.cpp (Begin)
