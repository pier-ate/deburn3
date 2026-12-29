// The incoming race snapshot of an online game: two pointers inside g_game (0x004A71A0), +0x2DFA4 and +0x2DFA8.
// They must be places in g_game, not globals of their own (ReceiveSnapshot, 0x2AEC0 / 0x2AEC6).
#pragma once
#include "game/b3game.h"

struct CSnapHeader;                 // vehicle/snapshotbuffer.h

struct SSnapshotIn
{
    CSnapHeader *header;            // +0x00 (0x004D5144)
    char        *data;              // +0x04 (0x004D5148)
};

#define g_snapshotIn IN_OBJECT(g_game, 0x2dfa4, SSnapshotIn *)  // 0x004D5144
