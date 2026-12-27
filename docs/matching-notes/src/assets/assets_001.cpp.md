# Matching notes: src/assets/assets_001.cpp

How this file was matched, copied from its comments by tools/matchnotes.py. A record of work, not a description of the code.

## File

TODO(merge): these belong in the owners' headers (render/, score/, input/).
main() drives g_game through CB3Game::Init (0x15A60), LoadStep (0x15F10), Update (0x165F0)
and ShutdownRace (0x16D00); esc54 replaced the CGameObjStartup/CNetSessionShutdown views.

## 0x00156400 main

FUNCTION: 0x00156400 _main
The `push ebp; and esp,-8` frame with no local: main is a stack-alignment provider (esc34, R7b): its own
deleted double plus aligned-frame callees (the driver's Init/LoadStep/Update/RenderLoadingFrame stand-ins).
Not CONV_ALIGN_OBJ (a deleted CVec2): an 8-aligned object here takes EBX away as a parameter register from
every function below main (esc57: 0x1CA220, 0x1CE100, 0x1596B0, ... got their EBX param on the stack).

(b4x) d3d8ltcg's body expands here: CDevice::m_PushBufferSize 0x360A00 and m_PushSegmentSize 0x3609FC

The event ids of the race types outside a series, a forward and a reversed one each; game/eventrecords.cpp reads them. dp1: here by their address only,
which says that they belong to a file of rows 411-415: between the audio of row 410 and the first path of the navigation screen, which LTCG lays out
in front of everything vehiclelist.cpp (row 416, whose table holds its address) defines.
