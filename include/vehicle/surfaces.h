// Small helpers of the entity-table TU (src/vehicle/surfaces.cpp, 0x10F8D0-0x115FC0).
// Provisional views; only fields the decompiled functions touch are named.
#ifndef VEHICLE_SURFACES_H
#define VEHICLE_SURFACES_H

#include "core/inobject.h"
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

// 0x0010FCE0: R in ECX, S in EDX, outA in EDI, outB in ESI, the rest on the stack (caller-pop).
struct CVec2;
float SegmentSegmentDistance(const CVec2 *p, const CVec2 *q, float *tA, float *tB,
                             const CVec2 *r, const CVec2 *s, CVec2 *outA, CVec2 *outB);
void InitCrashSlot(CEntitySlot *slot);                  // 0x00114270 (slot=EAX)
void LinkSlot(CEntityTable *table, int index);          // 0x00111AC0 (table=EAX, index=ECX)

// What 0x111750 reads of a racer: its entity slot (+0x16C) and a signed slot number (+0x218).
struct CSlotRacer
{
    char         pad000[0x16C];
    CEntitySlot *m_slot;                // +0x16C
    char         pad170[0x218 - 0x170];
    signed char  m_218;                 // +0x218
};
// The entity table's pool count (+0xE6C8C) and the per-car pair record array at 0x0064AF64 (12 bytes each).
struct CSlotPair
{
    CRacer *m_racer;                    // +0x00
    char    pad04;
    char    m_5;                        // +0x05
    char    m_6;                        // +0x06
    char    pad07[5];
};
#define g_slotPairs IN_OBJECT(g_world, 0x3c564, CSlotPair (*)[])  // 0x0064AF64
struct CPairFlowCar { char pad00[0x116B]; char m_116B; char pad116C[0x2428 - 0x116C]; char m_2428; };   // +0x116B, +0x2428
struct CFlowCar;                        // race/flowrecord.h
#define g_flowCars IN_OBJECT(g_world, 0x123490, CFlowCar *(*)[])  // 0x00731E90 (seen through CPairFlowCar here)

void UnlinkSlot(CEntityTable *table, int index);        // 0x00111BD0 (table=EDX, index=EDI)

// A contact between two entity slots, as the contact handlers see it (0x001135E0, 0x00113890, 0x00113960,
// 0x00112E70): the contact result first, then the two slots. Formerly named CCollisionPair here, which clashed
// with vehicle/collisionhull.h's CCollisionPair (the 0x210-byte hull-pair work block filled by SetupPair
// 0x10A9D0, a different object); esc42 renamed this one. Evidence: 0x1135E0 reads point/normal/depth/hit
// through the same pointer (src/vehicle/surfaces.cpp CHitResult), a/b by every handler.
struct CSlotContact
{
    CVec4         point;                // +0x00 contact point
    CVec4         normal;               // +0x10 contact normal
    float         depth;                // +0x20 penetration
    CEntitySlot  *a;                    // +0x24
    CEntitySlot  *b;                    // +0x28
    bool          hit;                  // +0x2C
    char          pad2D[3];
    // 0x00114F30 (this=EAX, two stack pointers, ret 8): bounces each car's contact velocity off its surface normal.
    void Func_114F30(CVec4 *va, CVec4 *vb);
    // 0x00111CD0 (this=EAX, world on the stack, ret 4): classifies the pair, runs the matching contact handler, then
    // spawns the debris/breaker effects for two touching cars.
    void Func_111CD0(void *world);
};
typedef char CheckSize_CSlotContactB[((char *)&((CSlotContact *)0)->b - (char *)0) == 0x28 ? 1 : -1];
typedef char CheckSize_CSlotContactHit[((char *)&((CSlotContact *)0)->hit - (char *)0) == 0x2C ? 1 : -1];
// 0x001121F0 (contact on the stack, ret 4; not decompiled): the plain car-vs-car response with no part locks.
void __stdcall Func_1121F0(CSlotContact *pair);
// 0x00113890 (stack arguments, ret 8): box-box test of the pair, then takedown scoring and the crash response.
void __stdcall HandleCrashedPair(void *world, CSlotContact *pair);
// 0x00114730 (world=EAX, slot=ESI): not decompiled.
bool Func_114730(void *world, CEntitySlot *slot);
// 0x00113960 (ret 8; holds an aligned frame). The body never reads the world, but the game's callers still push it: a
// one-member struct by value keeps its stack slot under LTCG, a plain pointer is dropped (h7v, 0x1135E0).
struct SContactWorld { void *table; };
void __stdcall Func_113960(SContactWorld world, CSlotContact *pair);
// 0x00112E70 (ret 8; not decompiled): the car-vs-wall sibling of HandleCarContact 0x1135E0.
void __stdcall Func_112E70(void *world, CSlotContact *pair);
// 0x00114F30 (this=EAX, two stack pointers, ret 8; surfaces.cpp, not decompiled): called by 0x113960 with
// two stack CVec4 outputs.
// 0x0010C550 / 0x0010C570 / 0x0010C590 (crashprops.cpp, x=EAX, caller-pop, 0x17 bytes each; not decompiled):
//   0x10C550 returns *(char *)x is 0, 1 or 2; 0x10C570 returns x[+0x19] && x[+0x18] (bytes);
//   0x10C590 returns x[+0xC] && x[+0x14] (dwords). Callers: 0x111CD0, 0x113960, 0x10DD20.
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

// 0x00114610 (a=EDI, b=ESI): whether two entity slots may interact.
bool CanSlotsInteract(const CEntitySlot *a, const CEntitySlot *b);


// The crash-effect pool: 16 objects of 0x780 bytes at +0xC4380 of the world, a 64-bit in-use mask at +0xE9CA0,
// and a table of 4-byte cue handles (count at 0x737680, entries from 0x737690; byte 3 of a handle is its state).
struct CCrashObj
{
    virtual void v0();
    virtual void Release();             // slot 1 (+4)
    char          pad04[0x210 - 0x04];
    char          m_210;                // +0x210 nonzero = not stealable
    char          pad211[0x220 - 0x211];
    unsigned     *m_220;                // +0x220 the cue handle it owns
    float         m_224;                // +0x224 age (smaller = steal first)
    char          pad228[0x780 - 0x228];
    // 0x0011A020 (this=EAX, model=EDI, vec=EBX, cue on the stack, ret 4): not decompiled.
    bool Init(const CMatrix *model, const float *vec, unsigned *cue);   // returns true (p255_veh)
};
// The cue table is ONE object (w30a; f13a: the game reloads the count after a `cues[count]` store): the count at
// +0x00, the handles from +0x10. It lies inside the 0x737674 g_crashPropTable (debug/entitymgr.h: +0xC looseCount,
// +0x1C loose[]; the +0x06/+0x08/+0x0C bytes are surfaces.cpp's g_cueRows / g_cueCounts / g_cueRecs).
struct SCueTable { int count; char pad04[12]; unsigned cues[16]; };
#define g_crashCueTable IN_OBJECT(g_world, 0x128c80, SCueTable *)  // 0x00737680 (was g_crashCueCount 0x737680 + g_crashCues 0x737690)

// The slot as 0x114730 fills it in: the kind (6), the pool index, the model/vector of the effect and its object.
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
struct CCrashWorld
{
    char        pad000[0x70];
    CEntitySlot slots[1];               // +0x70
};

#endif
