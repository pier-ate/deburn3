# Matching notes: include/frontend/frontendrequest.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

What the race that just ended hands to the results and award screens: texts, medals, rounds, what became open.
ONE object of 0x3A0 bytes in the game (0x00463C78, up to g_carSlots 0x00464018). ResetFrontEndRequest 0x61B20, Func_61BF0,
Func_61E40 and RefreshMenuLists 0x62470 reach +0x00..+0x39D through one pointer, Func_61FC0 fills it at the end of a race.
The flow states and widgets read the same bytes: never declare one of them as a global of its own. (p3x)
Names follow the use; m_<offset> where the use does not tell.
