# Matching notes: src/hud/timer.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x0005A3F0 CB3HUDTimer::Init

FUNCTION: 0x0005a3f0
esc136: the bar's v/u are stored through a float* view of the pair (v first), which keeps both stores and
the texel scale above Place's position temporaries as in the game; member stores (bar->v, bar->u) gave 51.

esc199: the game divides 38 (0x399654) and then multiplies by the folded 27/174 (0x3B2094 = 0.155172408)

## 0x0005A640 CB3HUDTimer::Refresh

FUNCTION: 0x0005a640
esc689: the old "m_shown store scheduled one instruction early" residue (score 6, source-order insensitive) was
the harness: its _snprintf stand-in was a /GL leaf, the game's is the non-LTCG CRT (timer.snprintf.nogl.cpp).
