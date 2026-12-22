// Placeholder views for the crash-physics object (src/vehicle/crashprops.cpp, 0x10C3B0-0x10EDF0).
// Only the fields the decompiled accessors touch are named.
#ifndef VEHICLE_CRASHPROPS_H
#define VEHICLE_CRASHPROPS_H

#include <stddef.h>
#include "core/matrix.h"
#include "core/random.h"

// 0x60-byte state block at +0x160 of the crash object.
struct CCrashState
{
    CVec4          a;                   // +0x00
    CVec4          b;                   // +0x10
    CVec4          c;                   // +0x20
    short          s30;                 // +0x30
    int            i34;                 // +0x34
    int            i38;                 // +0x38
    CVec4          d;                   // +0x40
    CVec4          e;                   // +0x50

    void CopyTo(CCrashState *out) const;    // 0x10E510 (this=ECX, out=EAX)
};

struct CCrashProp
{
    char           pad00[0xC0];
    CVec4          m_c0;                // +0xC0
    char           padD0[0x160 - 0xD0];
    CCrashState    m_state;             // +0x160

    CVec4 GetVec() const;               // 0x10C520 (this=ECX, result in EAX)
};

struct CEntityTable;
// 0x10E550 (index=EAX, table base=EDX): sets the 0x3C-byte record's float at +0x130 to -1, then calls 0x114D10.
struct CCrashRecord { float f[0x3C / 4]; };
struct CCrashRecords { char pad00[0x130]; CCrashRecord rec[1]; };
void ClearRecordSpeed(int index, CCrashRecords *records);


// The part-state block a vehicle points to at +0xCC4 (CVehicle::m_partState): a target position, its
// time stamp and flag bytes.
struct CPartVec3 { int x, y, z; };
struct CPartState
{
    char          pad000[0x1000];
    CPartVec3        m_target;             // +0x1000
    float         m_targetTime;         // +0x100C
    char          pad1010[4];
    unsigned char m_mode;               // +0x1014
    unsigned char m_flags;              // +0x1015
    unsigned char m_dirty;              // +0x1016
};
struct CVehicle;
// 0x10E610 (target=ECX, car=EDX): stores the target and stamps the part state as changed.
void SetPartTarget(const CPartVec3 *target, CVehicle *car);

// An object with a vtable whose slot 2 (+8) the 0x10E580 reset calls with (index, 0).
struct ICrashSlotOwner
{
    virtual void V0();
    virtual void V1();
    virtual void ResetSlot(int index, int zero);        // slot 2
};
// One flow-car mark of the record table (12 bytes at +0x278 + 12 * g_hudCarCount).
struct CFlowMark
{
    float f0;                           // +0x00
    int   i4;                           // +0x04
    bool  b8;                           // +0x08 random coin flip (rand * scale > 0.5)
    bool  b9;                           // +0x09
    bool  bA;                           // +0x0A
    char  padB;
};
// The record table at 0x64ACE8 as 0x10E580 sees it: a generator (a, b) at +0, the 0x3C-byte records from +0x130,
// the flow marks from +0x278.
struct CRecordTable
{
    CRandom       m_rng;                // +0x00
    char          pad08[0x130 - 0x08];
    CCrashRecord  rec[1];               // +0x130
    char          pad16C[0x278 - 0x16C];
    CFlowMark     marks[1];             // +0x278
};
// 0x10E580 (index=EAX, owner=ECX, table=ESI): resets a record slot and starts a new flow mark with a random flag.
// (h2c: the declaration order is the callers' set-up order, 0x114910 and 0x112E70.)
void Func_10E580(CRecordTable *table, ICrashSlotOwner *owner, int index);

// 0x0010ED30 (table=ECX, car=EDX): sometimes starts a breaking part's target at the car's position.
void Func_10ED30(CRecordTable *table, CVehicle *car);

// 0x0010CD10 (index=EAX, table, unused and dt on the stack, ret 0xC; caller 0x10D1C0): per-frame crash-prop trigger for one racer's slot car.
void __stdcall Func_10CD10(int index, CRecordTable *table, int unused, float dt);

// 0x0010D9E0 (box=EAX, quadrant=EDX, edge=ESI, point on the stack, ret 4; declared edge before quadrant so they land in ESI/EDX): where a point lies in a two-corner box.
void __stdcall Func_10D9E0(const CVec4 *box, int *edge, int *quadrant, const CVec4 *pt);

// 0x10EC10's car view (src/vehicle/crashprops.cpp): +0x2424 the towed car, +0x2428 its flag.
struct CSlotCar;
struct SCrashCar
{
    char          pad000[0x204];
    CMatrix      *m_matrix;             // +0x204
    char          pad208[0x2424 - 0x208];
    CSlotCar     *m_towed;              // +0x2424
    char          m_2428;               // +0x2428
    unsigned char m_2429;               // +0x2429

    void Func_10EC10(const CPartVec3 *vel, int unused, float limit, bool noNet);
};

// 0x0010C3B0 (a=EAX, b=ECX, axis on the stack): angle in degrees from a to b about axis, 0..360.
float SignedAngleAbout(const CVec4 *a, const CVec4 *b, const CVec4 *axis);

// The object 0x10DAC0 dispatches on: +8 the mode (1..6), +0x57C..+0x58C one float per mode.
struct SCrashModeObj
{
    char          pad000[8];
    int           m_mode;               // +0x008
    char          pad00C[0x57C - 0x0C];
    float         m_f57C;               // +0x57C
    float         m_f580;               // +0x580
    float         m_f584;               // +0x584
    float         m_f588;               // +0x588
    float         m_f58C;               // +0x58C
};
struct CCarView;
struct CMatrix;
// 0x0010DAC0 (flags=ECX, pts=EDX, three stack arguments, ret 0xC): applies the mode's float to the car view, or (mode 6) transforms a point.
bool __stdcall Func_10DAC0(int flags, const CVec4 *pts, SCrashModeObj *obj, CCarView *car, CMatrix *m);

// ---- p313_vehi: 0x10D490 / 0x10E690 views (src/vehicle/crashprops.cpp) ----
// A flow car as 0x10D490 sees it: velocity at +0xB0 (speed in w), steering at +0x1164, the follow flag at +0x116B,
// the towed car at +0x2424 (flag +0x2428).
struct CFlowWheel { char pad00[0x63]; char m_flag; char pad64[0xC0 - 0x64]; };    // +0x63 flag, 0xC0 apart
struct CFlowCarView
{
    char          pad00[0xB0];
    CVec4         m_vel;                // +0xB0 (w = speed at +0xBC)
    CVec4         m_up;                 // +0xC0
    char          padD0[0x204 - 0xD0];
    CMatrix      *m_matrix;             // +0x204
    char          pad208[0x870 - 0x208];
    CFlowWheel    m_wheels[4];          // +0x870
    char          padB70[0x1164 - 0xB70];
    float         m_steer;              // +0x1164
    char          pad1168;
    signed char   m_numWheels;          // +0x1169
    char          pad116A;
    char          m_follow;             // +0x116B
    char          pad116C[0x2424 - 0x116C];
    struct CSlotCar *m_towed;           // +0x2424
    char          m_2428;               // +0x2428
};
typedef char CheckSize_CFlowCarViewSteer[offsetof(CFlowCarView, m_steer) == 0x1164 ? 1 : -1];
typedef char CheckSize_CFlowCarViewTowed[offsetof(CFlowCarView, m_towed) == 0x2424 ? 1 : -1];
extern float g_flowTune[4];             // 0x0041A4B0: 40, 1, 0.5, 10 (speed cap, steer steps, steer limit)
// 0x0010D490 (car=EAX, mark=EDI, rng and dt on the stack, ret 8; caller 0x10D1C0 loops over the flow cars):
// steers a flow car toward its target car, or starts a wave/horn event when it is close.
void __stdcall Func_10D490(CFlowCarView *car, CFlowMark *mark, CRandom *rng, float dt);

// The impact record 0x10E690 reads: a position, the energy at +0x20 and the two parts that touched.
struct SCrashPartRef { char m_state; char pad01[0xB]; struct SCrashCarView *m_car; };   // +0x0C the car
struct SCrashHit
{
    CPartVec3      m_pos;               // +0x00
    char           pad0C[0x20 - 0x0C];
    float          m_energy;            // +0x20
    SCrashPartRef *m_a;                 // +0x24
    SCrashPartRef *m_b;                 // +0x28
};
// 0x0010E690 (rng=ESI, hit on the stack, ret 4; caller 0x111CD0 passes g_64ACE8): may flag the touching cars' parts
// to break, start a breaking part, or hand the hit to SCrashCar::Func_10EC10.
void __stdcall Func_10E690(CRandom *rng, SCrashHit *hit);

// ---- p349_vehi: 0x10C5F0 view of the crash-record table (CB3World+0x3C2E8) ----
// One 0x3C-byte record (the table's +0x110 array; +0x20 is the float ClearRecordSpeed/0x10DD20 call f[0]).
struct CCrashSlotRec
{
    int   i00, i04, i08, i0c, i10, i14;
    bool  b18, b19, b1a;
    int   i1c;
    float f20, f24, f28, f2c;
    int   i30, i34;
    float f38;
};
// The whole table as the 0x10C5F0 initialiser sees it: the generator seed, 6 records, 64 flow marks, then
// the registered "CAD Properties" air-ram floats.
struct SCrashTableInit
{
    int           m_seedA;              // +0x00
    int           m_seedB;              // +0x04
    char          pad08[5];
    bool          m_0d;                 // +0x0D
    bool          m_0e;                 // +0x0E
    char          pad0F[0x110 - 0x0F];
    CCrashSlotRec slots[6];             // +0x110
    CFlowMark     marks[64];            // +0x278
    bool          m_registered;         // +0x578
    char          pad579[3];
    float         m_ramFrontCorner;     // +0x57C
    float         m_ramBackCorner;      // +0x580
    float         m_ramSide;            // +0x584
    float         m_ramFront;           // +0x588
    float         m_ramBack;            // +0x58C
    float         m_ramWorld;           // +0x590
    float         m_ramLowSpeed;        // +0x594
    int           m_598;                // +0x598
};
typedef char CheckSize_SCrashTableInit598[offsetof(SCrashTableInit, m_598) == 0x598 ? 1 : -1];
typedef char CheckSize_SCrashTableInitMarks[offsetof(SCrashTableInit, marks) == 0x278 ? 1 : -1];
// 0x0010C5F0 (table on the stack, ret 4; caller 0x1AA33C CB3World::Prepare): clears the records and flow marks,
// registers the air-ram tuning floats with the ValueDB and seeds the generator. Always true.
bool __stdcall Func_10C5F0(SCrashTableInit *table);
extern const char *g_cadCfgPath;        // 0x003EBDC8 ("../Export/ValueDB/Physics/cad.cfg")

// 0x0010D1C0 (two stack arguments, ret 8; caller 0x110ECB with the table at 0x64ACE8): per-frame crash-prop timers.
void __stdcall Func_10D1C0(CRecordTable *table, float dt);

#endif
