// Where the recording of another player's crash is received in the online Crash Party, before ReceiveSnapshot (gamemodes/onlinemode.cpp)
// copies it to g_snapshot and plays it. The two pointers are +0x60 and +0x64 of that mode's rules object
// (CB3OnlineTurnBasedCrashLogic, g_game+0x2DF44; there COnlineStateMode::m_state and m_modelBuffer2): memory blocks that its
// Prepare takes and that are 0 otherwise. The network handlers fill them (net/snapshotheaderhandler.cpp, net/snapshothandlers.cpp).
// They must be places in g_game (0x004A71A0), not globals of their own (ReceiveSnapshot, 0x2AEC0 / 0x2AEC6).
#pragma once
#include "game/b3game.h"

struct CSnapHeader;                 // vehicle/snapshotbuffer.h

struct SSnapshotIn
{
    CSnapHeader *header;            // +0x00 (0x004D5144)
    char        *data;              // +0x04 (0x004D5148)
};

#define g_snapshotIn IN_OBJECT(g_game, 0x2dfa4, SSnapshotIn *)  // 0x004D5144
