# Matching notes: include/cg1/spriteview.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The cg1 2D library's sprite view (0x1C66F0-0x1C68C0; src/cg1/render2d/render2d_006.cpp). Split out
of render/eatrax.h (esc54) so hud/hudwidget.h's CHudView (the same object as the HUD sees it, pools
at +0x2C) can forward to it without eatrax.h's CFont. MERGE ITEM: one class in include/cg1.
