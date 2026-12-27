# Matching notes: include/cg1/wstring.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

Two definitions of the copy (RULES R6e): WStrCpy above is the header inline expanded in place;
WStrCopy is the plain function at 0x001B2DF0 (wstring.cpp; dst=EAX, src=ECX, returns the end),
which the game calls from 11 functions: render2d/sprites 0x1C3750/0x1C3A80/0x1C4030, 0xAEE30,
0x5A010 (awards), 0x81BB0 (screens/driverdetails), 0x8A340, 0xC8CD0, 0x17A720 (score_003); 0xD19F0 and
0xEF600 are not decompiled yet (esc41). Every call there is out of line: use WStrCopy, not
WStrCpy under inline_depth(0).

WStrFormat with one string argument, as a `static __forceinline` wrapper (RULES esc44). Use it in a caller
whose body holds an aligned object (a CVec2/CVec4 local, or an inline helper's temporary such as
ShowTextPanel's) where the game still passes arg4 in EBX (`xor ebx,ebx` before the call, 0x14 bytes
popped): called directly from such a body, WStrFormat's EBX parameter moves onto the stack in the whole
program (R11/esc43). 0xAA2F0 ShowJoinProgress (esc168), 0xC8CD0 FeTitleApplyStyle (esc170).
