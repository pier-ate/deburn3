# Matching notes: src/frontend/render/panelsprite.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000FA840 DrawFePanel

m64x (88 -> MATCH, plain C++; two changes, each worse alone, 118 and about 88): q[4] / q[5] through CVec2::Set (its by-value parameters are
the values that stay in registers up to the midpoints; y is evaluated first), and corner 18 and the colours written straight into the scratch
array: through a pointer or reference local fewer of its components have a symbol before q[0].y, and the first midpoint's y sum turns (opsort).
About 100 forms before that only moved the field stores around (i4s, k2s, m5c, m8h, m10h, m17s).
FUNCTION: 0x000fa840 ?DrawFePanel@@
Draw callback of the panel sprite: a textured body, a coloured gradient strip and a textured end cap.
