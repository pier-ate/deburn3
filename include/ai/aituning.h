// AI tuning: the object at 0x0047A140, filled with defaults and registered with the ValueDB
// (../Export/ValueDB/AI/defaults.cfg, 73 values) by 0x16AFD0 (src/ai/aituning.cpp) at boot.
// Field names come from the registration keys where known.
#ifndef AI_AITUNING_H
#define AI_AITUNING_H

#include "core/defs.h"

struct CAITuning
{
    float m_values[0x3A];               // +0x000 (to be named from the registrations)
    float m_e8;                         // +0x0E8 (default 7.0; -1 disables the timer in 0x169490)
    float m_rest[0x60 - 0x3B];

    void Init();                        // 0x16AFD0 (this=EAX)
};

extern CAITuning g_aiTuning;            // 0x0047A140
extern CgsID     g_aiEventId;           // 0x0047A138 (just before g_aiTuning; set by 0x169490, ai_005)

#endif
