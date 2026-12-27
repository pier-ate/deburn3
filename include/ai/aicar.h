// An AI driver as the code that only needs its car sees it, and the gap between two cars.
#ifndef AI_AICAR_H
#define AI_AICAR_H

#include "vehicle/carentity.h"

// The AI driver (vtable 0x3B1204; five of them, 0x2470 bytes each, in the world object 0x60EA00). The same object as
// ai/aidriver.h's CB3AICar.
struct CAIDriver
{
    char        m_pad0000[0x40];
    CVec4       m_pos;                  // +0x40 (ai/aiarbitrator 0x16AE20)
    char        m_pad0050[0x18C4 - 0x50];
    struct CRoadSeg *m_roadSegment;     // +0x18C4 the road under it (CRaceProgress::roadSegment, roadNode)
    unsigned short m_roadNode;          // +0x18C8
    char        m_pad18CA[0x1920 - 0x18CA];
    int         m_kind;                 // +0x1920 CRaceProgress::kind
    char        m_pad1924[0x2408 - 0x1924];
    float       m_targetSpeed;          // +0x2408 CB3AIDriver::m_targetSpeed (ai/b3aidriver.h)
    char        m_pad240C[0x2440 - 0x240C];
    CCarEntity *m_car;                // +0x2440

    bool IsCarFlag1550();               // 0x171880 (ai/aigaps; this=EAX, ret AL)
};

// 0x1716D0 (ai/aiavoidance) and 0x1717B0 (ai/aigaps): a in EAX, b in ECX, result in XMM0.
float CarGapAhead(const CCarEntity *a, const CCarEntity *b);

#endif
