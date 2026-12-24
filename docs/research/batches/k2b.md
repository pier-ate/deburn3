k2b (Opus): rendering and effects, fresh rewrites
STATUS: in progress

va | result | builds | note
0x41480 FeViewPassA | NONMATCHING 375 -> 31 | ~900 (3 s per 5) | instructions all equal, only the order of 12 float slots left. Tap by tap, `y0 + p0` with a zero variable p0
0x41EC0 FeViewPassB | NONMATCHING 636 -> 79 | ~2,300 | all but one store equal, rest slots. Position, mask coordinate, taps per vertex; zero variables left / top

RULES
1. ZERO VARIABLE. `float p0 = 0.0f;` used as `y0 + p0` is folded AFTER common subexpressions are found, so it leaves a separate
   value (`movaps xmm0,xmm3` of a value that is then changed, or a second slot holding a copy of an existing one). The literal
   `y0 + 0.0f` is folded by the front end and leaves nothing. Signature: the game copies or spills an unchanged value a second time
   where a table of values k = 0..n has an element without an operation. 0x41480: 255 -> 71 by this alone; 0x41EC0: 636 -> 575, and
   again for the mask corner (`(left + iu) * cx`: 96 -> 79).
2. The same value stored to two vertices back to back is not a paired store in the source: plain per-vertex setters, tap by tap
   (0x41480) or vertex by vertex (0x41EC0), with each value written out as an expression, give it.
3. `x0 + o1 + dx`, not `lx0 + o1` with `lx0 = dx + x0` in a local (0x41480: 400 -> 255).

FILES: src/render/water.cpp
