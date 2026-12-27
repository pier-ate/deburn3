# Matching notes: src/hud/laptimer.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00051650 CB3HUDLapTimer::Init

FUNCTION: 0x00051650
esc107 (43 -> 16 -> 0): &g_textBank escaped in the driver (the game loads g_textBank->strings after the
m_totalText stores, R6g), and the bar's u/v written through a float pointer (as an inline SetUV would): a
store through another pointer may alias the inlined Place's stores, so it stays before them as in the game
(bar->u straight off `bar` was sunk past them: 16). The AllocSprite loop order is fixed by a per-iteration root local.

## 0x00051970 CB3HUDLapTimer::Refresh

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
==== end of data ====
