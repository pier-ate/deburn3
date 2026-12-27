# Matching notes: src/track/neartrafficdebug.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0002C140 DrawNearTrafficBounds

FUNCTION: 0x0002c140  (esc674 MATCH 140 -> 0: the harness links the real CLine3D::Draw (neartrafficdebug.line3d.cpp; 140 -> 6, the whole-program score) and `count` is read before corner[3].z is stored (6 -> 0); the notes below were taken against the old Draw stand-in; history: esc509 155 -> 140: the driver's CLine3D::Draw stand-in holds a counter across its calls (the real body's own ESI local), so `this` goes to EDI as in the game (conv DIFF(regs) esi -> SAME); left: red's slot (game 0x90, above corner; all 24 orders of the four outer declarations give 140, red inside the loop 176) and the 1.0-before-0.0 colour stores; older: the out-of-line TransformPoint for the racer's box and the inlined loop copies are reproduced by the driver's inlining budget (HARNESS-LINK /d2:-inlT55, esc9; the harness default inlines all eight); esc436: the driver's CLine3D::Draw stand-in now lets `this` escape (it never read a/b, so LTCG dropped every line copy and p[]: 309 -> 180), and the racer-box part is its own block (green and p[] closed before the loop: the game's loop puts q1 in green's slot; frame 0x114 = game, 180 -> 155); left: frame order (game low->high: line 0x10, green 0x30, corner 0x40, red 0x90; ours puts red at the bottom), the 0.0/1.0 colour store order, car->world in ESI (game EDI); tried: red declared after the block (208), line/corner/red declaration order (155))
esc669: 140, no change from renaming red / green / corner / line (8 names: identifiers do not move slots
here, unlike 0x114270 whose locals reach an inlined __asm helper). The game stores both colours' 1.0 fields
first (red.r, red.a, green.g, green.a) and their four 0.0 fields after the corner stores, next to the first
TransformPoint call: the two colours are initialised together at the top, by something other than our two
aggregate initialisers (ours stores each colour's four fields in order).
Called from the main loop (0x1400F) when the app's debug flag at +0x25F0 is set.
