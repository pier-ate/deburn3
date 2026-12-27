# Matching notes: include/cg1/font.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The cg1 bitmap font (drawn by src/cg1/render2d/render2d_005.cpp; g_graphicsManager+0x10 and
g_graphicsManager.m_font 0x004D6180 point to one). Shared by render/eatrax.h and hud/hudwidget.h (esc355: they
used to define two different `struct CFont`s, so no TU could include both).
