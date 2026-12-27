# Matching notes: src/frontend/flow/C_vt_003AC1F4.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00069210 C_vt_003AC1F4::OnMessage

FUNCTION: 0x00069210
Shows the choice screen (g_screenMgr+0x3294); accepting it opens the detail screen
(g_screenMgr+0xFF8) for the two stored choices, "back" returns to state +0x138 or re-shows the
choice screen in mode 1.
esc511: ChoiceViewShow 0x89950 is called directly, not through the inline CChoiceView::Show
forwarder: the provider realign (`and esp,-8`) counts aligned callees before inlining, so the
forwarder hid one (esc54_names2 drift). Each arm makes its own Show call; the compiler merges the
two tails and keeps the shared zero in EBX (a `mode` variable instead gave `test eax,eax`).
