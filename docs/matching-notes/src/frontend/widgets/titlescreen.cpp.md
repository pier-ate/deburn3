# Matching notes: src/frontend/widgets/titlescreen.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x000EE710 C_vt_003AB510::Func_EE710

FUNCTION: 0x000ee710 ?Func_EE710@C_vt_003AB510@@ (esc250: decompdecomp's body and harness context (real AddChild /
SetupFontText / SetImage bodies, the data escaped); this=EBX, returns true)
Builds the title screen (the screen at 0x55A0xx, C_vt_003ABF14::Func_8D790): a root node under the front-end root
(white, alpha 0: Slot0 fades it in) and an inner node at 0x4088D0, then the texts "A Criterion Games Production"
(#188, 26 high), the EA line (#3395, 21 high), the prompt (#0, 27 high, drawn by Draw2DTextB in layer + 1), the
two-part line #189 + #190 (23 high, centred together in g_fe_571F2C, 30 to the right) and the logo (455x146).

## 0x000EEF50 C_vt_003AB510::Func_EEF50

`a.y = g_fe_4088D0.w * t + krCameraNameY;`
q17x: 0x4088DC, the inner node's height, not a float of its own

==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
