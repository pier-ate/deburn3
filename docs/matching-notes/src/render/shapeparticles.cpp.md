# Matching notes: src/render/shapeparticles.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
(q8x: kParticleGravity is read by AddParticle 0x3C0D0, in addshape.cpp until the two are one file.)

## 0x0003C390 DrawShapePool

FUNCTION: 0x0003c390 ?DrawShapePool@@YAXPAUCShapeParticlePool@@M@Z
Matching notes (esc432, f10b, f16b): a free function (caller-pop); XGMatrixIdentity(&world) before AND after the
rotation call; pi/180 as the literal 0.017453292f, not the const object g_k3A1248; the tint clamped z, y, x into
locals then stored x, y, z, w. f16b 32 -> MATCH: the axis is a default-constructed XGVECTOR3 whose x, y, z are
assigned as three statements from by-value CVec4 copies (Vec4X/Y/Z); the three-argument constructor loads and
stores the components in another order (the member assignments in the order x, z, y score 4).
Draws every live particle: position = p + v*t + g*t^2 (y floored at landY), spun about its axis,
then world * view-projection transposed into vertex-shader constants 0x70..0x73, the tint
(first particle's colour clamped to 0.2) in 0x60.
