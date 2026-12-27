# Matching notes: include/hud/letterboxwidget.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The texture drawn on the bars (0x00464658) and the unit UV rectangle (0x0056FD98 / 0x0056FDA0).
esc389: this was `g_hudBarTexture`, which hudbar.h declares for 0x0046093C ("hud_element01"): one name for two
objects. The front end's widgets name 0x464658 g_feTexture464658 too (C_vt_003AB4F0.cpp, C_vt_003AB4D0.cpp).

q15x: a constant of frontend/widgets/C_vt_003AB4F0.cpp.
