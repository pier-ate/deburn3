// What the AI code reads from the world car entities (include/vehicle/carentity.h). Names are
// placeholders.
//
// MERGE ITEM (include/vehicle/carentity.h): CCarEntity has a CMatrix at +0x10 (rows: right +0x10,
// up +0x20, at +0x30, position +0x40) and a CVec4 velocity at +0x18E0 (player-car class, 0x4AD0
// bytes). These accessors stand in for the members until that header is extended.
#ifndef AI_AICAR_H
#define AI_AICAR_H

#include "core/matrix.h"

struct CCarEntity;

inline const CVec4 &CarAt(const CCarEntity *c)       { return *(const CVec4 *)((const char *)c + 0x30); }
inline const CVec4 &CarPos(const CCarEntity *c)      { return *(const CVec4 *)((const char *)c + 0x40); }
inline const CVec4 &CarVelocity(const CCarEntity *c) { return *(const CVec4 *)((const char *)c + 0x18E0); }

inline bool CarFlag1550(const CCarEntity *c)         { return *((const bool *)c + 0x1550); }

// The AI driver (vtable 0x3B1204, 5 x 0x2470 bytes in the entity container 0x60EA00; classes.md
// section 4.1, family F10). Only the fields decompiled code uses.
struct CAIDriver
{
    char        m_pad0000[0x2440];
    CCarEntity *m_car;                  // +0x2440

    bool IsCarFlag1550();               // 0x171880 (ai_015; this=EAX, ret AL)
};

// 0x1716D0 (ai_014) and 0x1717B0 (ai_015): a in EAX, b in ECX, result in XMM0.
float CarGapAhead(const CCarEntity *a, const CCarEntity *b);

#endif
