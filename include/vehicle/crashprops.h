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
struct CCrashRecords { char pad00[0x130]; CCrashRecord rec[1]; };
void StopRaceCarCrashing(int index, CCrashRecords *records);


// The part-state block a vehicle points to at +0xCC4 (CVehicle::m_damage): a target position, its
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
    virtual void Update();
    virtual void Release();
    virtual void ResetSlot(int index, int zero);        // slot 2
};
// One flow-car mark of the record table (12 bytes at +0x278 + 12 * g_hudCarCount).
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

// 0x10EC10's car view (src/vehicle/crashprops.cpp): +0x2424 the towed car, +0x2428 its flag.
struct CSlotCar;
struct SCrashCar
{
    char          pad000[0xB0];
    CVec4         m_velocity;           // +0xB0 (w = speed)
    char          pad0C0[0x204 - 0xC0];
    CMatrix      *m_matrix;             // +0x204
    char          pad208[0x210 - 0x208];
    unsigned char m_crashed;            // +0x210
    char          pad211[0x1446 - 0x211];
    unsigned char m_boostStart;         // +0x1446
    char          pad1447[0x1524 - 0x1447];
    int           m_powerslide;         // +0x1524
    unsigned char m_goodStart;          // +0x1528
    char          pad1529[0x2424 - 0x1529];
    CSlotCar     *m_towed;              // +0x2424
    char          m_isTrailer;               // +0x2428
    unsigned char m_driver;               // +0x2429 its driver in g_trafficDrivers
    char          pad242A;
    signed char   m_ownerSlot;          // +0x242B the slot of the player whose crash moves this traffic car

    void ExplodeVehicle(const CPartVec3 *vel, int unused, float limit, bool noNet);
};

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
    char          m_isTrailer;               // +0x2428
};
typedef char CheckSize_CFlowCarViewSteer[offsetof(CFlowCarView, m_steer) == 0x1164 ? 1 : -1];
typedef char CheckSize_CFlowCarViewTowed[offsetof(CFlowCarView, m_towed) == 0x2424 ? 1 : -1];
// 0x0010D490 (car=EAX, mark=EDI, rng and dt on the stack, ret 8; caller 0x10D1C0 loops over the flow cars):
// steers a flow car toward its target car, or starts a wave/horn event when it is close.
void __stdcall UpdateCrashingTraffic(CFlowCarView *car, CFlowMark *mark, CRandom *rng, float dt);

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
// 0x0010E690 (rng=ESI, hit on the stack, ret 4; caller 0x111CD0 passes g_crashActionDirector): may flag the touching cars' parts
// to break, start a breaking part, or hand the hit to SCrashCar::ExplodeVehicle.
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
