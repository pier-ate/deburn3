# Matching notes: src/frontend/render/iconwindows.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

render/iconwindows: the game's source file of row 337 of config/xcu/header_profiles.csv. Nothing but its constants and their start-up functions (0x2B6220 on)
is left of it in the game (q25x; the folder is that of its neighbours, the names of its own constants are ours).

`const float krIconSheetWidth  = 32.0f;`
0x00399748 (q37x) the texture of the windows below; no reader is known

`extern const float kIconValues[5] = { 9.0f, 5.0f, 1.0f, 16.0f, 15.0f };`
0x003997C8 the file's literal constants (q27x: five single ones; nothing reads them)

`CVec2 g_iconCycle(0.0f, krIconCycleRate);`
0x004A3620 (dp1: a pair; its y alone is computed at start-up (0x2B656C), so it lies among the zero vectors. Nothing reads it)

`CVec2 g_unread4093F0(9.0f, 5.0f);`
0x004093F0 (q38x: nothing reads it)
