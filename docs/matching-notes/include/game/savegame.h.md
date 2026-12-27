# Matching notes: include/game/savegame.h

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

The current profile's record (0x49C bytes; the live one is at 0x0044CB20, and g_profile 0x0044CFBC,
the dword right after it, points at it). The profile state continues past the record: g_profile,
g_profileResets +0x4A0, g_calculatedData +0x4A8, g_raceStats +0xB00 (esc315).

`int        m_clustersNeeded;`
+0x6C (p8x) disk clusters a save needs; the prompts tell how many are missing

The profile record handed over by value in a one-member struct. Func_1E180 0x1E180 never reads its argument,
yet the game's caller pushes it and the callee ends `ret 4`: an unread scalar parameter (or an unused `this`)
is dropped by the whole-program link, an unread aggregate is not (esc688 / esc692).
