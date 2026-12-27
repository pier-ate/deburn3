# Matching notes: src/render/render_012.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

(q8x, from core/gamedata.cpp) The four built-in shapes: corners, triangle strip, and the table that lists them. Shapes 1 and 3 are the same.

## 0x0003BFB0 CShapeParticlePool::CreateShape

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====

`int g_fxListNext = 0;`
0x004A1D14 (q34x: from physics/corona.cpp; it stands behind render_009.cpp's in the block of explicit zeros)

(q34x) The four pools' 40 + 60 + 40 + 60 particles (g_fxPoolSizes, render_014.cpp). Until now 170 (16 KB): the last pool wrote over what follows.
