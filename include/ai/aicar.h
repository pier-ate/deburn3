// What the AI code reads from the world car entities: CCarEntity::m_world (at row, position),
// m_velocity and m_1550 (include/vehicle/carentity.h). Names are placeholders.
#ifndef AI_AICAR_H
#define AI_AICAR_H

#include "vehicle/carentity.h"

// The AI driver (vtable 0x3B1204, 5 x 0x2470 bytes in the entity container 0x60EA00; classes.md
// section 4.1, family F10). Only the fields decompiled code uses.
struct CAIDriver
{
    char        m_pad0000[0x40];
    CVec4       m_pos;                  // +0x40 (ai_005 0x16AE20)
    char        m_pad0050[0x2440 - 0x50];
    CCarEntity *m_car;                  // +0x2440

    bool IsCarFlag1550();               // 0x171880 (ai_015; this=EAX, ret AL)
};

// 0x1716D0 (ai_014) and 0x1717B0 (ai_015): a in EAX, b in ECX, result in XMM0.
float CarGapAhead(const CCarEntity *a, const CCarEntity *b);

#endif
