# Matching notes: src/gamemodes/onlinerace.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

C_vt_003A9528: the game's source file of row 49 of config/xcu/header_profiles.csv. Part of onlinemode.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).
Group C mode helpers and overrides, 0x28940-0x2C070 (config/tu_split.csv tu 45): the shared
online base (CModeCOnline), 0x3A9528 / 0x3AA240 (CModeCStated) and 0x3A98A0. Sibling TUs:
gamemodes/onlinecrashtour (0x3A9280), gamemodes/onlinecrash (0x3A9EA0).

`#include "net/sessionhost.h"`
IsSessionHost (esc41)

`#include "game/snapshotin.h"`
k2x: g_snapshotIn (0x004D5144, was two globals)
