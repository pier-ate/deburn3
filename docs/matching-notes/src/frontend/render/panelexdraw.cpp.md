# Matching notes: src/frontend/render/panelexdraw.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

`#define OWN_g_feArrowTexture`
(b6x) config/inobject_keep.txt

Matching: components read by value (i1p's accessor rule) keep the game's separate register copies.

## 0x000FAE00 DrawFePanelEx

FUNCTION: 0x000fae00 ?DrawFePanelEx@@ (m8h 54 -> MATCH: equal arms on the ADDRESS of g_fePanelColourWide (m5c: VC no longer shares the two
equal products, 28), edge.x + c[7].x in the top line (22), `pos.x + zero` in c[7]'s sum (turns 0xFB30C, the last pair m5c / m6c could
not move, but merges the two sums of c[9]), equal arms on the address of size in c[9]'s first arm (keeps them apart, 16), and the
colour stores of the bottom line in the game's order (16 -> 0; operand addresses only). i6s 1992 -> 210: UVs written field by field, the
texture vectors in g_2dCorners[10..], colour choices as if / else with both stores in each arm, the real 2D draw bodies in the
harness. j1s 210 -> 54: every corner through Set(x, y) in plain order with by-value component reads, the whole corner
set in both arms of each flag test)
Five textured rects (top-left corner, left edge, centre, top-right block, bottom-right corner) in the fill colour,
then the frame lines as gradient quads: left, right, top and bottom.
