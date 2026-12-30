// The crash director: the records of the crashes in play, how a crash starts, goes on and ends, which hits set a car on fire or blow
// it up, and the strengths of the "air ram" that pushes crashed cars (the "CAD Properties" of cad.cfg; the push itself is
// FireAirRamWithDirection in src/traffic/wreckparts.cpp). src/vehicle/crashdirector.cpp, 0x10C3B0-0x10EDF0.
#ifndef VEHICLE_CRASHDIRECTOR_H
#define VEHICLE_CRASHDIRECTOR_H

#include <stddef.h>
#include "core/matrix.h"
#include "core/random.h"

struct CVehicle;
struct CPoolCar;                        // vehicle/poolcar.h
struct CSlotContact;                    // vehicle/entitycontacts.h
struct CCarView;                        // traffic/carview.h

// A body's last contact: the 0x60 bytes from CRigidBodyFields::m_contactPoint (+0x160) on, to copy them at once.
struct CCrashState
{
    CVec4          point;               // +0x00 m_contactPoint
    CVec4          normal;              // +0x10 m_contactNormal
    CVec4          push;                // +0x20 m_contactPush
    short          surface;             // +0x30 m_contactSurface
    int            hitStrength;         // +0x34 m_hitStrength, a float; copied as a whole number
    int            kind;                // +0x38 m_contactKind
    CVec4          endA;                // +0x40 m_contactEnds
    CVec4          endB;                // +0x50

    void CopyTo(CCrashState *out) const;    // 0x10E510 (this=ECX, out=EAX)
};

// The class name under which GetDirection is written: any body (CRigidBodyFields, vehicle/carfields.h).
struct CCrashProp
{
    char           pad00[0xC0];
    CVec4          m_direction;                // +0xC0
    char           padD0[0x160 - 0xD0];
    CCrashState    m_state;             // +0x160

    CVec4 GetDirection() const;               // 0x10C520 (this=ECX, result in EAX)
};

// SCrashRecord::ends: which end of this car hit which end of the other.
enum ECrashEnds { ENDS_NOSE_TO_NOSE = 0, ENDS_NOSE_TO_TAIL = 1, ENDS_TAIL_TO_NOSE = 2, ENDS_TAIL_TO_TAIL = 3 };

// SCrashRecord::kind: why StartRaceCarCrashing pushed the car as it did. No reader is known.
enum ECrashKind
{
    CRASHKIND_NONE            = 0,      // no push, a forced one (DebugCrashEffect), or the slow car's by chance
    CRASHKIND_HEAVY_SIDE      = 1,      // its nose hit the side of a heavy vehicle: up at the rear corner
    CRASHKIND_RAMP            = 2,      // over 130 mph, one time in five: the other car becomes a ramp
    CRASHKIND_CORNERS         = 3,      // corner against corner: up at the side
    CRASHKIND_SAME_ENDS_SIDE  = 4,      // nose to nose or tail to tail, up at the side (by chance, not with a heavy one)
    CRASHKIND_SAME_ENDS_FAST  = 5,      // the same over 130 mph: up at the rear corner
    CRASHKIND_SAME_ENDS       = 6,      // the same otherwise: up at the front
    CRASHKIND_NOSE_TAIL_FRONT = 7,      // nose to tail, up at the front corner (by chance, not with a heavy one)
    CRASHKIND_NOSE_TAIL_FAST  = 8,      // the same push, for over 130 mph
    CRASHKIND_NOSE_TAIL       = 9,      // nose to tail otherwise: up at the rear corner
    CRASHKIND_TAIL_NOSE       = 10,     // hit from behind: up at the rear corner
    CRASHKIND_NO_CAR          = 11,     // no other car: a wall, or a crash that the game mode starts
    CRASHKIND_OTHER_SLOT      = 12      // a player's car that crashes in the slot of another racer
};

// The crash of one racer (0x3C bytes).
struct SCrashRecord
{
    int   ends;                         // +0x00 ECrashEnds
    int   kind;                         // +0x04 ECrashKind
    int   sideA;                        // +0x08 where the car was hit, from FindBoxSide: the side
    int   cornerA;                      // +0x0C ... and the corner, 0 = none
    int   sideB;                        // +0x10 the same of the other car
    int   cornerB;                      // +0x14
    bool  side;                         // +0x18 the nose hit at 45..135 degrees to the other's heading
    bool  hard;                         // +0x19 the other is a truck, a big rig, a bus, a tram or a trailer
    bool  fast;                         // +0x1A over 130 mph
    int   otherType;                    // +0x1C the other's TRAFFICTYPE_; TRAFFICTYPE_CAR for a racer's car
    float time;                         // +0x20 seconds of the crash that are left, -1 = no crash
    float addedTime;                    // +0x24 seconds that were added to it so far (at most 2)
    float holdTime;                     // +0x28 seconds for which the crash still gets time added, within the limit of addedTime
    float f2c;                          // +0x2C 0.25; no reader found
    int   spun;                         // +0x30 1 = it had the extra kick along or round its up axis (UpdateCrashingRaceCar)
    int   rolled;                       // +0x34 1 = it had the extra roll
    float slideTime;                    // +0x38 how long no more than two wheels have been off the ground
};
typedef char CheckSize_SCrashRecord[sizeof(SCrashRecord) == 0x3C ? 1 : -1];

// Whether a slot, by its first byte (CEntitySlot::type), is that of a racer's car: 0, 1 or 2.
bool IsRacerSlot(const unsigned char *kind);            // 0x0010C550 (EAX)
bool HitSideOfHeavy(const SCrashRecord *record);        // 0x0010C570 (EAX): hard && side
bool BothHitAtCorners(const SCrashRecord *record);      // 0x0010C590 (EAX): cornerA && cornerB

// The mark of a crashed traffic car (12 bytes, in the order of g_crashedTraffic).
struct SCrashedTrafficMark
{
    float slideTime;                           // +0x00 how long all its wheels have been on the ground
    CPoolCar *target;                       // +0x04 the car it steers into, a racer's, 0 = none
    bool  rolled;                           // +0x08 it had its roll; also set at the start for half of the cars, by chance
    bool  thrown;                           // +0x09 it was thrown into a spin
    bool  noTarget;                         // +0x0A true from the start, false once it has a target; no reader found
    char  padB;
};

// CB3CrashActionDirector::m_debugEffect: the crash that DebugCrashEffect forces, for a test. The first five kick the car with one
// of the "Air Ram" strengths, at that place.
enum EDebugCrash
{
    DEBUGCRASH_NONE         = 0,        // the crash is chosen as usual
    DEBUGCRASH_FRONT_CORNER = 1,
    DEBUGCRASH_BACK_CORNER  = 2,
    DEBUGCRASH_SIDE         = 3,
    DEBUGCRASH_FRONT        = 4,
    DEBUGCRASH_BACK         = 5,
    DEBUGCRASH_RAMP         = 6         // the car gets a ramp of collision planes
};

// The crash director, g_crashActionDirector (0x0064ACE8, CB3World+0x3C2E8): a random generator that many crash effects share,
// a record per racer, a mark per crashed traffic car, and the strengths of the kicks, registered as "CAD Properties".
struct CB3CrashActionDirector
{
    CRandom       m_rng;                // +0x000
    int           m_debugEffect;        // +0x008 EDebugCrash; nothing sets another value than _NONE
    bool          m_startValue0C;       // +0x00C 0 at the start of the game; no reader known
    bool          m_crashStreamHeld;    // +0x00D a local player's crash is about to end: no crash gets more time, and its sound is held
    bool          m_0e;                 // +0x00E no reader found
    char          pad00F[0x110 - 0x0F];
    SCrashRecord  slots[6];             // +0x110
    SCrashedTrafficMark     marks[64];            // +0x278
    bool          m_registered;         // +0x578
    char          pad579[3];
    float         m_ramFrontCorner;     // +0x57C
    float         m_ramBackCorner;      // +0x580
    float         m_ramSide;            // +0x584
    float         m_ramFront;           // +0x588
    float         m_ramBack;            // +0x58C
    float         m_ramWorld;           // +0x590 head-on into a wall
    float         m_ramLowSpeed;        // +0x594 factor for a crash below 100 mph
    int           m_prepared;           // +0x598 0 at the start of the game, 1 from the first Prepare on
};
typedef char CheckSize_CB3CrashActionDirector598[offsetof(CB3CrashActionDirector, m_prepared) == 0x598 ? 1 : -1];
typedef char CheckSize_CB3CrashActionDirectorMarks[offsetof(CB3CrashActionDirector, marks) == 0x278 ? 1 : -1];

// 0x10E550 (index=EAX, director=EDX): ends the crash of a racer (its time becomes -1) and clears its crashing bodies (0x114D10).
void StopRaceCarCrashing(int index, CB3CrashActionDirector *director);

// Three floats, copied as whole numbers.
struct CPartVec3 { int x, y, z; };
// 0x10E610 (target=ECX, car=EDX): blows the car up; `target` is the place that is noted as that of the explosion.
void IgniteVehicle(const CPartVec3 *target, CVehicle *car);

// 0x10E580 (index=EAX, car=ECX, director=ESI): starts the crash of a traffic car that racer `index` caused.
void StartTrafficCrashing(CB3CrashActionDirector *director, CPoolCar *car, int index);

// 0x0010ED30 (director=ECX, car=EDX): a car that lands after a fall of over 30 m may blow up.
void HandleCrashingVehicleWorldCollision(CB3CrashActionDirector *director, CVehicle *car);

// 0x0010CD10 (index=EAX, director, unused and dt on the stack, ret 0xC; caller 0x10D1C0): extra kicks for a racer's sliding wreck.
void __stdcall UpdateCrashingRaceCar(int index, CB3CrashActionDirector *director, int unused, float dt);

// 0x0010D9E0 (box=EAX, quadrant=EDX, edge=ESI, point on the stack, ret 4): where a point lies in a two-corner box.
void __stdcall FindBoxSide(const CVec4 *pt, const CVec4 *box, int *quadrant, int *edge);

// 0x0010C3B0 (a=EAX, b=ECX, axis on the stack): angle in degrees from a to b about axis, 0..360.
float SignedAngleAbout(const CVec4 *a, const CVec4 *b, const CVec4 *axis);

// 0x0010DAC0 (flags=ECX, otherBox=EDX, three stack arguments, ret 0xC): kicks the car as m_debugEffect says, or (6) gives
// it a ramp.
bool __stdcall DebugCrashEffect(int flags, const CVec4 *otherBox, CB3CrashActionDirector *director, CCarView *car, CMatrix *m);

// 0x0010D490 (car=EAX, mark=EDI, rng and dt on the stack, ret 8; caller 0x10D1C0 loops over the crashed traffic cars):
// steers a crashed traffic car towards its target car and throws it into a spin when it is close; or rolls one that slides.
void __stdcall UpdateCrashingTraffic(CPoolCar *car, SCrashedTrafficMark *mark, CRandom *rng, float dt);

// 0x0010E690 (rng=ESI, hit on the stack, ret 4; caller 0x111CD0 passes the crash director's): may set the touching cars
// smoking or burning, or blow one of them up (IgniteVehicle, CPoolCar::ExplodeVehicle).
void __stdcall HandleCrashingVehicleVehicleCollision(CRandom *rng, CSlotContact *hit);

// 0x0010C5F0 (director on the stack, ret 4; caller 0x1AA33C CB3World::Prepare): clears the records and marks,
// registers the air-ram tuning floats with the ValueDB and seeds the generator. Always true.
bool __stdcall PrepareCrashDirector(CB3CrashActionDirector *director);
extern const char *g_cadCfgPath;        // 0x003EBDC8 ("../Export/ValueDB/Physics/cad.cfg")

// 0x0010D1C0 (two stack arguments, ret 8; caller 0x110ECB with the director at 0x64ACE8): per-frame update of all crashes.
void __stdcall UpdateCrashDirector(CB3CrashActionDirector *director, float dt);

#endif
