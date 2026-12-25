// The incoming race snapshot of an online game (k2x): two pointers inside g_game (0x004A71A0), +0x2DFA4 and +0x2DFA8.
// As globals of their own nothing in the program stores into them, so the whole-program link took loads of them out of the
// memory order and exchanged the two loads of ReceiveSnapshot's memcpy (0x2AEC0 / 0x2AEC6). TODO(header): members of CB3Game
// (game/raceobj.h, in pad2D7B8).
#pragma once
#include "game/raceobj.h"

struct CSnapHeader;                 // vehicle/netsnapshot.h

struct SSnapshotIn
{
    CSnapHeader *header;            // +0x00 (0x004D5144)
    char        *data;              // +0x04 (0x004D5148)
};

#define g_snapshotIn (*(SSnapshotIn *)((char *)&g_game + 0x2DFA4))
