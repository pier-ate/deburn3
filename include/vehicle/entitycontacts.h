// Contacts between cars, crashed cars and loose objects, and what happens to them (src/vehicle/entitytable.cpp,
// 0x10F8D0-0x115FC0).
#ifndef VEHICLE_ENTITYCONTACTS_H
#define VEHICLE_ENTITYCONTACTS_H

#include "core/inobject.h"
#include "core/matrix.h"
#include "vehicle/entitytable.h"

// A driving traffic car (CB3TrafficVehicle) as AddCrashedCar sees it; it is not crashed, despite both names.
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
void InitCrashSlot(CEntitySlot *slot);                  // 0x00114270 (slot=EAX)
void LinkSlot(CEntityTable *table, int index);          // 0x00111AC0 (table=EAX, index=ECX)

// What InduceTrafficVehicleCrash (0x111750) reads of its two cars: of the traffic car its entity slot, of the car that
// hits it the racer whose crash it belongs to. Neither is a racer.
struct CSlotRacer
{
    char         pad000[0x16C];
    CEntitySlot *m_slot;                // +0x16C
    char         pad170[0x218 - 0x170];
    signed char  m_racerIndex;                 // +0x218
};
// One record per crashed traffic car (12 bytes each, at 0x0064AF64), here with the car that crashed it.
struct CSlotPair
{
    CRacer *m_racer;                    // +0x00
    char    pad04;
    char    m_5;                        // +0x05
    char    m_6;                        // +0x06
    char    pad07[5];
};
#define g_slotPairs IN_OBJECT(g_world, 0x3c564, CSlotPair (*)[])  // 0x0064AF64
struct CPairFlowCar { char pad00[0x116B]; char m_crashSteering; char pad116C[0x2428 - 0x116C]; char m_isTrailer; };   // +0x116B, +0x2428
struct CFlowCar;                        // race/flowrecord.h
#define g_flowCars IN_OBJECT(g_world, 0x123490, CFlowCar *(*)[])  // 0x00731E90 (seen through CPairFlowCar here)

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
    char          pad2D[3];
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

// The entity table seen by the proximity scan (0x00114E60): the 0x70 bytes before the slots hold, per racer,
// a list of up to 16 crashed traffic cars near the racer's car, and a count; the crashed cars are an array at +0xE6B80.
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
// 0x00114E60 (table=ESI): lists, for each racer, the crashed traffic cars closer than 16 m.
void BuildNearLists(CProximityTable *table);

// qsort comparator (0x00110AD0, stack arguments, caller-pop). Despite the name the order is ascending.
int __cdecl CompareFloatsAscending(const float *a, const float *b);

struct CPoolTableView;
// 0x00111140 (table=EAX): calls slot 1 (Release) of every object in the table's six pools.
void ReleasePools(CPoolTableView *table);

// 0x00114610 (a=EDI, b=ESI): whether two entity slots may interact.
bool CanSlotsInteract(const CEntitySlot *a, const CEntitySlot *b);


// A prop knocked loose: 32 objects of 0x780 bytes at +0xC4380 of the entity table, of which DynamisePropBody uses the
// first 16, with a 64-bit in-use mask at +0xE9CA0.
struct CCrashObj
{
    virtual void v0();
    virtual void Release();             // slot 1 (+4)
    char          pad04[0x210 - 0x04];
    char          m_crashed;                // +0x210 nonzero = part of a running crash: not taken over
    char          pad211[0x220 - 0x211];
    unsigned     *m_prop;                // +0x220 its record in SLoosePropTable
    float         m_endTime;                // +0x224 when it disappears; the earliest is taken over first
    char          pad228[0x780 - 0x228];
    // 0x0011A020 (this=EAX, model=EDI, vec=EBX, prop on the stack, ret 4).
    bool Init(const CMatrix *model, const float *vec, unsigned *prop);   // returns true
};
// The loose props of g_crashPropTable 0x737674 (debug/entitymgr.h: looseCount at +0xC, loose[] at +0x1C), one 4-byte SCrashProp
// each, whose byte 3 is the state. Must stay one object. The bytes between are entitytable.cpp's g_numPropTypes, g_propCounts and
// g_propLists.
struct SLoosePropTable { int count; char pad04[12]; unsigned props[16]; };
#define g_loosePropTable IN_OBJECT(g_world, 0x128c80, SLoosePropTable *)  // 0x00737680 (the handles at 0x737690)

// A CEntitySlot as DynamisePropBody (0x114730) fills it in for a loose prop (type 6); vec is the box.
struct CCrashSlot6
{
    char           type;                // +0x00
    char           pad01;
    char           index;               // +0x02
    char           pad03;
    const CMatrix *model;               // +0x04
    const float   *vec;                 // +0x08
    void          *obj;                 // +0x0C
};
// The world's entity slots as 0x114730 sees them.
struct CCrashWorld
{
    char        pad000[0x70];
    CEntitySlot slots[1];               // +0x70
};

#endif
