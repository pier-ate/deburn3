# Matching notes: src/frontend/render/medalpilesprite.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000FA4E0 CFeSpriteSetup::SetupMeter

FUNCTION: 0x000fa4e0 ?SetupMeter@CFeSpriteSetup@@
esc294: the sprite's tail written through the meter context (invSize, then rows and counts
a..d) matches; raw byte stores after invSize scheduled the byte loads differently (best 19).
Sets up a meter sprite 66 wide and 11 high per segment; the segment count is the average of
the four values (+5) / 6, stored with the four values in the bytes at +0x28..+0x2C.

## 0x000FA5F0 DrawFeMeter

FUNCTION: 0x000fa5f0 ?DrawFeMeter@@
(the inner loop as `if (i < count) { origin; do..while }` puts the zero origin stores after the count test;
esc245, ddc's form: the cell offset as a CVec2, then x/y scalars pos + offset.)
Draw callback of the meter sprite: lights counts[row] six-per-line cells, rows 3..0 in turn.
