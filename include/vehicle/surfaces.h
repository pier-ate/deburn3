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

void UnlinkSlot(CEntityTable *table, int index);        // 0x00111BD0 (table=EDX, index=EDI)

// A colliding pair as the contact handlers see it (0x00113890 and friends).
struct CCollisionPair
{
    char          pad00[0x24];
    CEntitySlot  *a;                    // +0x24
    CEntitySlot  *b;                    // +0x28
};
// 0x00113890 (stack arguments, ret 8): box-box test of the pair, then takedown scoring and the crash response.
void __stdcall HandleCrashedPair(void *world, CCollisionPair *pair);
// 0x00114730 (world=EAX, slot=ESI): not decompiled.
bool Func_114730(void *world, CEntitySlot *slot);
// 0x00113960 (ret 8): not decompiled; holds an aligned frame.
void __stdcall Func_113960(void *world, CCollisionPair *pair);
struct CRaceProgress;
// 0x00197A20 (progress=EDI): src/score/score.cpp.
void ScoreTakedownEvent(CRaceProgress *p);

// The entity table seen by the proximity scan (0x00114E60): the 0x70 bytes before the slots hold, per racer,
// a list of up to 16 nearby objects, and a count; the tracked objects are an array at +0xE6B80.
struct CProxObject { char pad00[0x204]; const CMatrix *model; };    // +0x204
struct CProximityTable
{
    unsigned char list[6][16];          // 0x00 nearby object indices per racer
    unsigned char count[16];            // 0x60 how many of those are filled
    CEntitySlot   slots[1];             // 0x70 (the slot's model is the racer car's matrix)
    char          pad100[0xE6B80 - 0x70 - sizeof(CEntitySlot)];
    CProxObject  *objects[64];          // 0xE6B80
    char          pad[0xE6C8C - 0xE6B80 - sizeof(CProxObject *[64])];
    int           objectCount;          // 0xE6C8C
};
// 0x00114E60 (table=ESI): lists, for each racer, the tracked objects closer than 16 units.
void BuildNearLists(CProximityTable *table);

// qsort comparator, descending (0x00110AD0, stack arguments, caller-pop).
int __cdecl CompareFloatsDescending(const float *a, const float *b);

struct CPoolTableView;
// 0x00111140 (table=EAX): calls slot 1 (Release) of every object in the table's six pools.
void ReleasePools(CPoolTableView *table);

#endif
