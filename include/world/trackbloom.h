// Track bloom settings record (flow record +0x8): the owner of two tunable values and a pending
// background load. src/world/trackbloom.cpp (config/tu_split.csv 0x19AE10-0x19B1B0).
#ifndef WORLD_TRACKBLOOM_H
#define WORLD_TRACKBLOOM_H

struct CTrackBloom
{
    bool  m_00;             // +0x00 cleared on reset
    char  pad01[3];
    int   m_04;             // +0x04 cleared on reset
    int   m_state;          // +0x08 0x18 after a reset
    unsigned m_loadId;        // +0x0C pending CLoadQueue request id (0 = none)
    float m_value0;         // +0x10 registered in the value database
    float m_value1;         // +0x14 registered in the value database
};

#include "game/locks.h"

// The three per-owner lock / buffer slots (placeholder names; 0x3FA5F4 is g_statusTable.m_rec924.busy+0x10). Typed as the
// 16-byte CLock they are read as (size at +8): as `int` each was a 4-byte object in the whole-program
// link and g_statusTable.m_rec174 + 8 landed on g_statusTable.m_rec934 (esc694: 0x19AE10's address map).

// 0x19B110 (bloom on the stack, ret 4): cancels the pending load, clears the record, marks the
// lighting of the local owner as changed and drops the two registered values.
void __stdcall ResetTrackBloom(CTrackBloom *bloom);

// 0x19AE10 (bloom on the stack, ret 4): the bloom's per-frame state machine.
bool __stdcall UpdateTrackBloom(CTrackBloom *bloom);

#endif
