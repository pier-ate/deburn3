// Contacts between cars, crashed cars and loose objects, and what happens to them (src/vehicle/entitytable.cpp,
// 0x10F8D0-0x115FC0).
#ifndef VEHICLE_ENTITYCONTACTS_H
#define VEHICLE_ENTITYCONTACTS_H

#include "core/inobject.h"
#include "core/matrix.h"
#include "vehicle/entitytable.h"
#include "vehicle/looseobjects.h"       // CCrashObj, CLooseBodyPart

// A driving traffic car (CB3TrafficVehicle) as AddTrafficCar sees it; it is not crashed, despite the name.
struct CCrashCar
{
    char          pad00[0x70];
    CMatrix       m_world;              // +0x70
    char         *m_body;               // +0xB0
    char          padB4[0x16C - 0xB4];
    CEntitySlot  *m_slot;               // +0x16C
};

// 0x0010FCE0: R in ECX, S in EDX, outA in EDI, outB in ESI, the rest on the stack (caller-pop).
struct CVec2;
float SegmentSegmentDistance(const CVec2 *p, const CVec2 *q, float *tA, float *tB,
                             const CVec2 *r, const CVec2 *s, CVec2 *outA, CVec2 *outB);
void UpdateSlotBounds(CEntitySlot *slot);                  // 0x00114270 (slot=EAX)
void LinkSlot(CEntityTable *table, int index);          // 0x00111AC0 (table=EAX, index=ECX)

// One record per crashed traffic car (12 bytes each, at 0x0064AF64): SCrashedTrafficMark (vehicle/crashprops.h) of the crash
// director, but seen from its second member on, so that the last bytes are the first member of the next record.
struct CSlotPair
{
    CRacer *m_racer;                    // +0x00 SCrashedTrafficMark::target, the car it steers into (a car, not a CRacer)
    char    pad04;                      // +0x04 its `rolled`
    char    m_5;                        // +0x05 its `thrown`
    char    m_6;                        // +0x06 its `bA`; no reader found
    char    pad07[5];
};
#define g_slotPairs IN_OBJECT(g_world, 0x3c564, CSlotPair (*)[])  // 0x0064AF64
struct CPoolCar;                        // vehicle/poolcar.h
#define g_crashedTraffic IN_OBJECT(g_world, 0x123490, CPoolCar *(*)[])  // 0x00731E90

void UnlinkSlot(CEntityTable *table, int index);        // 0x00111BD0 (table=EDX, index=EDI)

// A contact between two entity slots, as the contact handlers see it (0x001135E0, 0x00113890, 0x00113960,
// 0x00112E70): the contact result first, then the two slots. Not the same object as CCollisionPair in
// vehicle/collisionhull.h, the work block of the hull test.
struct CSlotContact
{
    CVec4         point;                // +0x00 contact point
    CVec4         normal;               // +0x10 contact normal
    float         depth;                // +0x20 despite the name the strength of the hit (an impulse), not a distance
    CEntitySlot  *a;                    // +0x24
    CEntitySlot  *b;                    // +0x28
    bool          hit;                  // +0x2C
    char          pad2D[3];             // +0x2D [0] is no padding: 1 a side swipe, 2 a shunt between two racers, else 0; no reader found
    // 0x00114F30 (this=EAX, two stack pointers, ret 8): keeps the two cars from being pushed into the wall or ground they touch.
    void RemoveSurfacePart(CVec4 *va, CVec4 *vb);
    // 0x00111CD0 (this=EAX, world on the stack, ret 4): runs the contact handler for the types of the two slots, then
    // damages both when they are crashed cars.
    void CollideAndRespond(void *world);
};
typedef char CheckSize_CSlotContactB[((char *)&((CSlotContact *)0)->b - (char *)0) == 0x28 ? 1 : -1];
typedef char CheckSize_CSlotContactHit[((char *)&((CSlotContact *)0)->hit - (char *)0) == 0x2C ? 1 : -1];
// 0x001121F0 (contact on the stack, ret 4): two racers' cars that touch, neither of them crashed.
void __stdcall RaceCarRaceCarResponse(CSlotContact *pair);
// 0x00113890 (stack arguments, ret 8): a car against a prop at the roadside: scores it and knocks it loose.
void __stdcall CarPropResponse(void *world, CSlotContact *pair);
// 0x00114730 (world=EAX, slot=ESI): turns the prop of the slot into a loose object.
bool DynamisePropBody(void *world, CEntitySlot *slot);
// 0x00113960 (ret 8): two bodies of which at least one is crashed or loose. It never reads the world, which must be
// passed as a one-member struct, because the linker drops an unread pointer (0x1135E0).
struct SContactWorld { void *table; };
void __stdcall BodyBodyResponse(SContactWorld world, CSlotContact *pair);
// 0x00112E70 (ret 8): a car against a driving traffic car.
void __stdcall VehicleTrafficResponse(void *world, CSlotContact *pair);
// 0x0010C550 / 0x0010C570 / 0x0010C590 (crashprops.cpp, x=EAX, caller-pop, 0x17 bytes each):
//   0x10C550 returns *(char *)x is 0, 1 or 2; 0x10C570 returns x[+0x19] && x[+0x18] (bytes);
//   0x10C590 returns x[+0xC] && x[+0x14] (dwords). Callers: 0x111CD0, 0x113960, 0x10DD20.
struct CRaceProgress;
// 0x00197A20 (progress=EDI): src/score/score.cpp.
void HandlePropHit(CRaceProgress *p);

struct CVehicleBank;                    // the whole entity table with its pools (vehicle/vehiclebank.h)
// 0x00114E60 (table=ESI): lists, for each racer, the crashed traffic cars closer than 16 m.
void BuildNearLists(CVehicleBank *table);

// qsort comparator (0x00110AD0, stack arguments, caller-pop).
int __cdecl CompareFloatsAscending(const float *a, const float *b);

// 0x00111140 (table=EAX): calls slot 1 (Release) of every object in the table's six pools.
void ReleasePools(CVehicleBank *table);

// 0x00114610 (a=EDI, b=ESI): whether two entity slots may interact.
bool CanSlotsInteract(const CEntitySlot *a, const CEntitySlot *b);

// The loose props of g_crashPropTable 0x737674 (world/entitymgr.h: looseCount at +0xC, loose[] at +0x1C), one 4-byte SCrashProp
// each, whose byte 3 is the state. Must stay one object. The bytes between are entitytable.cpp's g_numPropTypes, g_propCounts and
// g_propLists.
struct SLoosePropTable { int count; char pad04[12]; unsigned props[16]; };
#define g_loosePropTable IN_OBJECT(g_world, 0x128c80, SLoosePropTable *)  // 0x00737680 (the handles at 0x737690)

#endif
