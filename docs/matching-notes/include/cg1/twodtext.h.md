# Matching notes: include/cg1/twodtext.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

2D library: the by-reference draw helpers of the text draw callbacks (esc176; names are placeholders).
Used by render2d/sprites (0x1C2110, 0x1C2210, 0x1C5230, 0x1C5330) and hud/awardmessage.cpp (StrikeScoreDraw 0x55400).

The callbacks pass their offsets BY REFERENCE to these helpers. An rvalue argument (`size * scale`,
`CVec2(0, 0)`, `Vec2(nx, ny)`) then lives in a reference temporary, and the draws' temporaries share one
slot (the game's zero origin reuses the first draw's slot; the outline's two ring temporaries and the zero
share one slot). Vec2 returns through a named local (VC7.1 has no NRVO), so its value is built in its own
slot and copied into the reference temporary with two integer moves, as the game does. The textured helpers
bind the texture after the offset argument is evaluated, so the offset product comes before the
Set2DTexture compare. Kept out of cg1/twod.h, which ~70 headers and TUs include.

esc678: DrawTexStrip / DrawTexRects are __forceinline (no out-of-line copies in the game; the whole-program
link called them from 0x1C2110 / 0x1C5230, both harness MATCHes).
