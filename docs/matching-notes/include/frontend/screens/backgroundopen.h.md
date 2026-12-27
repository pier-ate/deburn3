# Matching notes: include/frontend/screens/backgroundopen.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

CB3BackgroundComponent::Open (0xB9620) as the game expands it at a call with a constant mode (h17d). The whole body
is here, not the taken case alone: the constant switch folds, but the vectors of the other cases still give the
caller its 16-byte alignment and frame, and the texture id its register (0x774B0 14 -> 0).
Keep it the same as src/frontend/widgets/C_vt_003AB4F0.cpp.

`#include "frontend/C_vt_003AB5D8.h"`
g_iconRects 0x005576B0: [0] is the unit rectangle (q3x: it had a second name here, defined nowhere)
