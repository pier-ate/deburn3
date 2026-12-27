# Matching notes: src/frontend/widgets/replaysymbol.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000D5F30 C_vt_003AB598::SlideBars

FUNCTION: 0x000d5f30 ?SlideBars@C_vt_003AB598@@QAEXM@Z
Matching notes: the bars are placed with the inline CFeSprite::Place, whose by-reference anchor/pivot/size
locals get their own slots (esc51). esc303: the layout globals are not escaped in the driver (the game
never takes their addresses: the g_fe_571450 load then moves above the draw store), and the XMM numbers
follow first use: 64.0 (size.y) first, then phase (pivot.y, the XMM4 param), then w read late.
Slides the two bars in from the top and bottom; phase 0 = fully in.

## 0x000D60F0 C_vt_003AB598::Release

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
