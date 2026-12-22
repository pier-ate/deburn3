h1f: render near / mid misses (radialblur, C_vt_003AB368, water, render_006, render_007)

## Results
va | size | status (old -> new score) | attempts | note
0x3FEE0 RenderLobbyCube (render/water) | 992 | MATCH (91 -> 0) | ~45 builds with 0x3FA20 | typed member expressions instead of one char* local per address; restore through `m = view; &m[1]`; dirty flag set after the target rectangle; harness: real d3d8ltcg.lib
0x3FA20 RenderEnvCube (render/water) | 994 | MATCH (103 -> 0) | same | same source shape
0x40B90 InitCubeProbe (render/water; not assigned) | 230 | NONMATCHING (270 -> 65) | 17 | checkable now (real library); left: frame 0x28 vs 0x24, EBP/ESI/EBX homes
0x41480 FeViewPassA (render/water; not assigned) | - | NONMATCHING (574 -> 555) | 0 | harness effect
0x33130 FlushFlareA (render/render_006) | 1545 | NONMATCHING (99 -> 19) | ~45 | reference for the sky value; MatrixInverse / BlurSlotSet COMDAT; statement positions. Left: 5 moved rows (second texture bind vs the green conversion, both in ECX)
0x33740 FlushFlareC (render/render_006; not assigned) | - | NONMATCHING (389 -> 356) | 0 | BlurSlotSet COMDAT stand-in
0x365D0 CTrail::AddPoint (render/render_007) | 486 | NONMATCHING (120 -> 68, convention now SAME) | ~45 + 9 min permuter | four vector stores through one by-value setter (SetPointVec). Permuter best 59 has wrong semantics (pool->current = 1), not used
0x49E40 DrawBoostSprite (C_vt_003AB368) | 385 | NONMATCHING (51, unchanged) | 8 | natural corner order in every form 94-139
0x2EF90 InitBlurEffects (radialblur) | - | NONMATCHING (37, unchanged) | 7 | font / zero-store forms 37-52
0x2F650 (78), 0x49AD0 (48), 0x496E0 (80) | | not attempted | 0 | source and notes read only
0x31AB0 (21), 0x488A0 (62), 0x4A470 (222), 0x4D310 (16), 0x32930 (236), 0x17F7E0 (16), 0x35A80 (19) | | not attempted | 0 | budget

Final rebuild, tuscore --cmp against the baselines saved before any edit: water 14 -> 16 of 20, render_006 5/11,
render_007 12/15, radialblur 24/28; 0 lost, 0 worse. C_vt_003AB368 15/27 (comment change only, rebuilt: no change).

The coordinator's h1c levers (CSurfaceId getter for `and r,0xff`): 0x33130's three `and r,0xff` are the colour pack
(five equivalent forms compile the same), not a surface id. 0x367C0, 0x17F7E0 and 0x34130 were not tried with it.

## New rules
1. A game function that spills many `base + K` addresses to stack slots around a loop: write member expressions of a
   typed struct view, not one pointer local per address. The compiler's hoisted temporaries give the game's slots and
   their order, the same address in two slots included. 0x3FEE0 91 -> 53, 0x3FA20 103 -> 45 on the source alone.
2. D3D-heavy TUs: link the real d3d8ltcg.lib and keep stand-ins only for the immediate-mode object (drawprim.obj),
   but define EVERY symbol of that object (DrawVertices*, SetVertexData*, PrimeVertexCache, D3D::FastCopyToWC), else the
   linker pulls it and reports duplicates. The library's Get/SetTransform load the device pointer into a register
   ahead of the previous matrix copy; about 20 stand-in forms did not give that together with 0x40660.
   harness/render/water.d3d.cpp is the pattern. Address-take D3D::MakeRequestedSpace and the library callees.
3. A literal NULL argument can make LTCG expand a library callee at that one site (SetTexture(3, NULL) at T >= 56);
   a named NULL local keeps the call. 0x3E520 609 -> 0 in the same link.
4. `const float &x = global` for a value added to several memory operands gives the game's
   `movaps xmm0,xmm1; addss xmm0,[m]`; a macro / plain expression gives `movss xmm0,[m]; addss xmm0,xmm1`. 0x33130 99 -> 62.
5. Game stores `x, z, w, y` with `movaps xmm2,xmm0` for y = w: a by-value setter (x, y, z, w) called with the same value
   twice (0x365D0 120 -> 68; it also fixed the convention: height XMM5).
6. A caller that reloads ECX = 0 or EAX = &local after a small callee: `extern inline` on the callee (MatrixInverse
   0x32930: 99 -> 92; BlurSlotSet 0x313A0: 50 -> 33).
7. Where a colour pack is scheduled a few rows off, move the texture binds / first vertex store around it: the
   form of the pack expression never mattered (9 forms, identical code), its position did (19-118).

## Merge items
- MatrixInverse 0x32930 and BlurSlotSet 0x313A0 are `extern inline` in src now. flare.h / radialblur.h still declare them
  plainly (unchanged). Not checked in a whole-program link (ltcgfull was out of scope): check their other callers there.
- RenderBloom 0x3E520 has the named NULL (`noTexture`) because of the harness's inliner threshold; the whole-program
  link has its own threshold, so its effect there is unknown.

## symbols.csv rows
none

## Behaviour bugs
none found

## Files changed
src/render/water.cpp
src/render/render_006.cpp
src/render/render_007.cpp
src/render/radialblur.cpp
src/render/C_vt_003AB368.cpp (comment only)
harness/render/water.drv.cpp
harness/render/water.d3d.cpp
harness/render/water.cube.cpp
harness/render/water.bloom.cpp
harness/render/water.blur.cpp
harness/render/water.load.cpp
harness/render/water.lobby.cpp
harness/render/render_006.drv.cpp
