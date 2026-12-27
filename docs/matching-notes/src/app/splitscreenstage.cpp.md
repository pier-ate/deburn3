# Matching notes: src/app/splitscreenstage.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00020B30 CB3TwoPlayerSplitScreenStage::Render

FUNCTION: 0x00020b30
(esc101: matches with SetupBoostFx declared (view, racer, fx): the game sets up `mov eax,racer` before
`mov ebx,view`, so view is declared first; the camera2 pointer local gives `mov ebx,edi`.)
