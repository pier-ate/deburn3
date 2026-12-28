// Crashes in play: what breaks off or gives way when cars touch, and the "air ram" that pushes crashed cars
// (the "CAD Properties" of cad.cfg). src/vehicle/crashprops.cpp, 0x10C3B0-0x10EDF0. The cars are seen through
// partial views.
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

// A crashed car or loose object: its crash state.
struct CCrashProp
{
    char           pad00[0xC0];
    CVec4          m_direction;                // +0xC0
    char           padD0[0x160 - 0xD0];
    CCrashState    m_state;             // +0x160

    CVec4 GetVec() const;               // 0x10C520 (this=ECX, result in EAX)
};

struct CEntityTable;
// 0x10E550 (index=EAX, table base=EDX): sets the 0x3C-byte record's float at +0x130 to -1, then calls 0x114D10.
struct CCrashRecord { float f[0x3C / 4]; };
// g_crashActionDirector up to these records, one per racer (CRecordTable below shows more of it).
struct CCrashRecords { char pad00[0x130]; CCrashRecord rec[1]; };
void StopRaceCarCrashing(int index, CCrashRecords *records);


// Three floats, copied as whole numbers.
struct CPartVec3 { int x, y, z; };
struct CVehicle;
struct CPoolCar;                        // vehicle/poolcar.h
// 0x10E610 (target=ECX, car=EDX): stores the target in the car's SCarDamage (partTarget) and marks the damage as changed.
void SetPartTarget(const CPartVec3 *target, CVehicle *car);

// An object with a vtable whose slot 2 (+8) the 0x10E580 reset calls with (index, 0).
struct ICrashSlotOwner
{
    virtual void Update();
    virtual void Release();
    virtual void ResetSlot(int index, int zero);        // slot 2
};
// One flow-car mark of the record table (12 bytes at +0x278 + 12 * g_numFlowCars).
struct CFlowMark
{
    float slideTime;                           // +0x00
    int   target;                           // +0x04
    bool  rolled;                           // +0x08 random coin flip (rand * scale > 0.5)
    bool  thrown;                           // +0x09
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
void StartTrafficCrashing(CRecordTable *table, ICrashSlotOwner *owner, int index);

// 0x0010ED30 (table=ECX, car=EDX): sometimes starts a breaking part's target at the car's position.
void HandleCrashingVehicleWorldCollision(CRecordTable *table, CVehicle *car);

// 0x0010CD10 (index=EAX, table, unused and dt on the stack, ret 0xC; caller 0x10D1C0): per-frame crash-prop trigger for one racer's slot car.
void __stdcall UpdateCrashingRaceCar(int index, CRecordTable *table, int unused, float dt);

// 0x0010D9E0 (box=EAX, quadrant=EDX, edge=ESI, point on the stack, ret 4): where a point lies in a two-corner box.
void __stdcall FindBoxSide(const CVec4 *pt, const CVec4 *box, int *quadrant, int *edge);

// 0x0010C3B0 (a=EAX, b=ECX, axis on the stack): angle in degrees from a to b about axis, 0..360.
float SignedAngleAbout(const CVec4 *a, const CVec4 *b, const CVec4 *axis);

// The object 0x10DAC0 dispatches on: +8 the mode (1..6), +0x57C..+0x58C one float per mode.
struct SCrashModeObj
{
    char          pad000[8];
    int           m_mode;               // +0x008
    char          pad00C[0x57C - 0x0C];
    float         m_ramFrontCorner;               // +0x57C
    float         m_ramBackCorner;               // +0x580
    float         m_ramSide;               // +0x584
    float         m_ramFront;               // +0x588
    float         m_ramBack;               // +0x58C
    float         m_ramWall;               // +0x590 head-on into a wall (0x10DD20)
    float         m_ramSlowScale;          // +0x594 factor for a crash below 100 mph (0x10DD20)
};
struct CCarView;
struct CMatrix;
// 0x0010DAC0 (flags=ECX, pts=EDX, three stack arguments, ret 0xC): applies the mode's float to the car view, or (mode 6) transforms a point.
bool __stdcall DebugCrashEffect(int flags, const CVec4 *pts, SCrashModeObj *obj, CCarView *car, CMatrix *m);

// 0x0010D490 (car=EAX, mark=EDI, rng and dt on the stack, ret 8; caller 0x10D1C0 loops over the flow cars):
// steers a flow car toward its target car, or starts a wave/horn event when it is close.
void __stdcall UpdateCrashingTraffic(CPoolCar *car, CFlowMark *mark, CRandom *rng, float dt);

struct SCrashPartRef { char m_state; char pad01[0xB]; CPoolCar *m_car; };   // +0x0C the car, a racer's (CVehicle) or a wreck
// The impact record 0x10E690 reads: a position, the energy at +0x20 and the two parts that touched.
struct SCrashHit
{
    CPartVec3      m_pos;               // +0x00
    char           pad0C[0x20 - 0x0C];
    float          m_energy;            // +0x20
    SCrashPartRef *m_a;                 // +0x24
    SCrashPartRef *m_b;                 // +0x28
};
// 0x0010E690 (rng=ESI, hit on the stack, ret 4; caller 0x111CD0 passes g_crashActionDirector): may flag the touching cars' parts
// to break, start a breaking part, or hand the hit to CPoolCar::ExplodeVehicle.
void __stdcall HandleCrashingVehicleVehicleCollision(CRandom *rng, SCrashHit *hit);

// ---- the crash-record table (CB3World+0x3C2E8) as 0x10C5F0 sees it ----
// One 0x3C-byte record (the table's +0x110 array; +0x20 is the float ClearRecordSpeed/0x10DD20 call f[0]).
struct CCrashSlotRec
{
    int   quadrant, kind, quadA, edgeA, quadB, edgeB;
    bool  side, hard, fast;
    int   otherType;
    float time, f24, f28, f2c;
    int   i30, i34;
    float f38;
};
// The whole table as the 0x10C5F0 initialiser sees it: the generator seed, 6 records, 64 flow marks, then
// the registered "CAD Properties" air-ram floats.
struct SCrashTableInit
{
    int           m_seedA;              // +0x00
    int           m_seedB;              // +0x04
    int           m_startValue08;       // +0x08 set to 0 at the start of the game, like the next; no reader known
    bool          m_startValue0C;       // +0x0C
    bool          m_crashStreamHeld;                 // +0x0D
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
    int           m_prepared;           // +0x598 0 at the start of the game, 1 from the first Prepare on
};
typedef char CheckSize_SCrashTableInit598[offsetof(SCrashTableInit, m_prepared) == 0x598 ? 1 : -1];
typedef char CheckSize_SCrashTableInitMarks[offsetof(SCrashTableInit, marks) == 0x278 ? 1 : -1];
// 0x0010C5F0 (table on the stack, ret 4; caller 0x1AA33C CB3World::Prepare): clears the records and flow marks,
// registers the air-ram tuning floats with the ValueDB and seeds the generator. Always true.
bool __stdcall PrepareCrashDirector(SCrashTableInit *table);
extern const char *g_cadCfgPath;        // 0x003EBDC8 ("../Export/ValueDB/Physics/cad.cfg")

// 0x0010D1C0 (two stack arguments, ret 8; caller 0x110ECB with the table at 0x64ACE8): per-frame crash-prop timers.
void __stdcall UpdateCrashDirector(CRecordTable *table, float dt);

#endif
