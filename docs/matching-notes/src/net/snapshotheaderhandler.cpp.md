# Matching notes: src/net/snapshotheaderhandler.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

net/snapshotheaderhandler: the game's source file of row 353 of config/xcu/header_profiles.csv. Part of networkplayer.cpp until q2x (tools/filesplit.py; the evidence is in
config/xcu/row_functions.csv).
Network player record (vtable 0x003AC6E8, 8 live instances at g_netSession+0x9A60, 0x4DB0 bytes)
and the message helpers around it (config/tu_split.csv tu 364, 0xFF090-0x104410). Only the
small functions are decompiled here so far. Names are placeholders.

`#include "game/snapshotin.h"`
k2x: g_snapshotIn.header (0x004D5144)
