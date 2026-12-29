# Matching notes: src/fx/crashramps.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

fx/crashramps. Part of crashcount.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

`extern const float g_k3A3360 = 3.2f;`
0x003A3360 (q37x: the copy all code reads, like the next)

## 0x0017D1F0 CModelFx2::Update

FUNCTION: 0x0017d1f0 ?Update@CModelFx2@@QAEXH@Z
f4b: 18 -> MATCH with the fourth quad written as six Fx2Vert calls in EACH arm (v[0]..v[5] in order); the
set-up the game runs before the `cmp mode, 2` branch is VC hoisting the arms' common v[0]/v[2] code, and the
hoisted p[3] temporary takes XMM3 because XMM2 belongs to the arms' 0.5f. CONV_ALIGN16_OBJ is needed for
`and esp, -16`.
Debug draw of the six corner points as three groups of triangles with the shadow texture (the pushed
argument is the texture; this=EDI). The game interleaves the vertex stores with the xmm reloads.

`SVec4Init g_fxModel2ColourData(0.5f, 0.5f, 0.5f, 1.0f);`
0x00416010 (dp1: from crashcount.cpp; behind this file's header vectors)
