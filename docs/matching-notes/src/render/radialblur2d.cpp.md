# Matching notes: src/render/radialblur2d.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

render/radialblur2d: the game's source file of row 341 of config/xcu/header_profiles.csv. Part of panelsprite.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).

## 0x000FAC70 FeEndView

FUNCTION: 0x000fac70
esc160: the entry push ebx needs an aligned entry: FeViewPassA/B are NEED (ALIGN_NEED in their stand-ins) and
the address is taken in aligned code (ALIGN_TAKE in the driver), as CB3SatNavComponent does in the game.
m10l (whole-program link 20 -> 0): the entry push also depends on how Func_DDCF0 takes the address: inside one
inline helper that calls four CVec2 inlines (FeEndViewQuad, src/frontend/widgets/satnav.cpp).
