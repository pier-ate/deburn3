# Matching notes: src/frontend/flow/renameprofile.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## 0x00068C50 C_vt_003AC1DC::OnMessage

FUNCTION: 0x00068c50
esc22: case 0x19 held dead code in the original. A label whose arm is non-empty at switch lowering is kept
(4 labels -> byte-index jump table over 3..0x1B; an empty `break` arm is dropped -> compare chain), and the
eliminated double-class temp is this function's own W object: with the three aligned screen callees that
makes 4 W, so the virtual realigns (`and esp,-8; push ecx`, R7b). CONV_ALIGN_NEED stands in for that code.
Shows screen C_vt_003AC09C (g_screenMgr+0x180C) and forwards its results 0x1A/0x1B back to it.
