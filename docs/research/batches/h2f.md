h2f: render near / mid misses, continuation of h1f (radialblur, C_vt_003AB368, water, render_006, render_007)

2 new harness MATCHes, 5 improved, 0 lost. 14 functions tried. Scores are from progress.py --force plus
tuscore.py --cmp against the baselines saved before the first edit.

## Results
va | size | status (old -> new score) | attempts | note
0x496E0 BoostFlameSide0 (render/C_vt_003AB368) | 1005 | MATCH (80 -> 0) | ~268 climber builds + 46 | tuning float read once, `span` named, tStep first, base before ly, t outside the loop
0x49E40 DrawBoostSprite (render/C_vt_003AB368) | - | MATCH (51 -> 0) | climb + 32 | `corners` declared just before its first store (99 when declared at the top), c.w restored right after the scale
0x40B90 InitCubeProbe (render/water) | - | NONMATCHING (65 -> 20) | climb + 97 | D3D8.h out-parameter helpers, for loop; left: store-back of locked.pBits, face copied through ECX, 8 slot rows
0x4A470 BoostFlameSide3 (render/C_vt_003AB368) | - | NONMATCHING (222 -> 120) | ~400 + ~150 | per-vertex stores in a searched, untidy order; tidy orders stop at 210
0x49AD0 BoostFlameSide1 (render/C_vt_003AB368) | - | NONMATCHING (48 -> 39) | ~340 + 92 | cols first, then inv, black, yBot, cols[0]
0x32930 MatrixInverse (render/render_006) | - | NONMATCHING (236 -> 203) | ~390 + 4 | copy-constructed rows, det in the game's y, z, x order (196 with y, x, z: not landed, another float sum)
0x35A80 CStreak::Update (render/render_007) | - | NONMATCHING (19 -> 12) | ~380 + 38 | max.w stored in both arms, limit at the top
0x365D0 CTrail::AddPoint (render/render_007) | - | NONMATCHING (68, no change) | ~280 + 91 | 64 exists, but moves the pool->current store away from the game's place: not landed
0x488A0 BoostFlameFrame (render/C_vt_003AB368) | - | NONMATCHING (62, no change) | two climbs | nothing lower
0x4AE40 (render/C_vt_003AB368) | - | NONMATCHING (29, no change) | 122 | nothing lower
0x31AB0 (render/radialblur) | - | NONMATCHING (21, no change) | 219 | nothing lower
0x2EF90 (render/radialblur) | - | NONMATCHING (37, no change) | 185 | climber best 36, not landed
0x33130 (render/render_006) | - | NONMATCHING (19, no change) | 101 | nothing lower
0x17F7E0 CoronaFxDraw (render/render_006) | - | NONMATCHING (16, no change) | 102 | nothing lower
0x2F650, 0x4D310, 0x33740, 0x367C0 | - | not-attempted | 0 | nothing built. 0x2F650: diff read only, generator build/agent_h2f/gl.py written but never run. 0x367C0: only stack-slot order differs (199 rows)

0x4B4D0 DrawBoostGlow reads 586 -> 686 in the comparison. The coordinator attributes this to the Draw2DTexturedStrip
0x1C7710 change; I did not edit that function, and did not measure the cause separately.

## New rules
1. Hill climb over a source generator (build/agent_h2f/hc.py): every statement of a straight-line block is a gene for its
   position, every expression a gene for its form. Several forms have to change together, so one-at-a-time sweeps
   (stmtsweep 9 variants, esc536 4 forms, all worse) had called 0x496E0 exhausted; the climb took 80 -> 30 -> 6 -> 2 -> 0.
   It paid on straight-line float code (0x496E0, 0x49E40, 0x4A470). The generic version (auto.py, forms derived from the
   source text) gave no match on 7 functions and only 48 -> 42 (0x49AD0) and 37 -> 36 (0x2EF90): a hand-written generator
   with real alternatives is what works.
2. The place of an aggregate local's declaration matters: `CVec2 corners[2]` just before its first store matches
   0x49E40, at the top of the function it scores 99 with the same statements.
3. For D3D object creation use the D3D8.h helpers with out-parameters (D3DDevice_CreateCubeTexture(.., &p->cube),
   D3DCubeTexture_GetCubeMapSurface(.., &p->faces[i])), not the *2 functions' return values: 0x40B90 65 -> 20.
4. Redundant parentheses around a product can change scheduling: `float tile = (a * b);` 39, without them 50 (0x49AD0,
   one case only, both built in the real harness).

## Merge items
none

## Proposed symbols.csv rows
none

## Behaviour bugs
none found

## Files changed
src/render/C_vt_003AB368.cpp
src/render/water.cpp
src/render/render_006.cpp
src/render/render_007.cpp
src/render/radialblur.cpp (annotations only)
No harness file and no shared header was changed.
