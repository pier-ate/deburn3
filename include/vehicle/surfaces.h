// Small helpers of the entity-table TU (src/vehicle/surfaces.cpp, 0x10F8D0-0x115FC0).
// Provisional views; only fields the decompiled functions touch are named.
#ifndef VEHICLE_SURFACES_H
#define VEHICLE_SURFACES_H

#include "core/matrix.h"
#include "vehicle/entitytable.h"

// A crashed car as AddCrashedCar sees it.
struct CCrashCar
{
    char          pad00[0x70];
    CMatrix       m_world;              // +0x70
    char         *m_body;               // +0xB0
    char          padB4[0x16C - 0xB4];
    CEntitySlot  *m_slot;               // +0x16C
};

void InitCrashSlot(CEntitySlot *slot);                  // 0x00114270 (slot=EAX)
void LinkSlot(CEntityTable *table, int index);          // 0x00111AC0 (table=EAX, index=ECX)

// qsort comparator, descending (0x00110AD0, stack arguments, caller-pop).
int __cdecl CompareFloatsDescending(const float *a, const float *b);

#endif
