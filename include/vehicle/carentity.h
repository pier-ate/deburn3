// CCarEntity: a car that somebody drives, as an object of the world (src/vehicle/applyforce.cpp and getposition.cpp,
// 0x1064B0-0x106630). CVehicle (vehicle/vehiclesim.h) adds what only the local player's car has. CPlayerCar
// (vehicle/playercar.h) is the same object with its virtual functions; the wrecks of traffic cars are in vehicle/poolcar.h.
#ifndef VEHICLE_CARENTITY_H
#define VEHICLE_CARENTITY_H

#include "core/inobject.h"
#include "core/matrix.h"
#include "vehicle/carfields.h"

struct CRacer;
struct CTrackAudio;                     // audio/trackaudio.h
struct CB3CrashActionDirector;          // vehicle/crashdirector.h
struct CSlotContact;                    // vehicle/entitycontacts.h
struct CRaceResult;                     // gamemodes/racestats.h

// CCarEntity::m_playerPlace: where an AI car is seen from the local player it is compared with (UpdatePlayerPlace 0x106370).
enum EPlayerPlace
{
    PLAYERPLACE_NONE   = 0,
    PLAYERPLACE_OWN    = 1,             // the car is a player's own
    PLAYERPLACE_AHEAD  = 2,             // ahead of that player
    PLAYERPLACE_BEHIND = 3              // behind: the driver is helped to catch up (0x1734C0)
};

// A car in the world. The members up to +0x1550 are CCarFields' (vehicle/carfields.h).
struct CCarEntity : public CCarFieldsAfter<CCarVtbl>
{
    // Up to +0x157F: the AI drivers' cars only (src/vehicle/aicarphysics.cpp). A network player's car has CPlayerCar::m_input here.
    bool          m_fullPhysics;            // +0x1550 near a local player: the car is simulated; else it only follows the road
    bool          m_lastFullPhysics;        // +0x1551 the same in the frame before
    char          m_brakingHard;            // +0x1552 brakes to a very low speed or to a stop: the only braking of an AI's car that lights its brake lights
    bool          m_aheadOfTime;            // +0x1553 set while the driver is past its catch-up laps and ahead of its time (0x171A10)
    signed char   m_comparedPlayer;         // +0x1554 the local player it is compared with (index into g_raceState.racerPool)
    char          pad1555[3];
    int           m_playerPlace;            // +0x1558 EPlayerPlace
    float         m_distanceShare;          // +0x155C how far away that player is: 0 at 40 m, 1 at about 140 m; scales the extra catch-up speed
    float         m_playerDistSq[2];        // +0x1560 squared distance to each local player
    CRacer       *m_driver;                 // +0x1568 the racer that drives it
    float         m_lastPedal;              // +0x156C the throttle in the frame before
    float         m_boostEndedTime;         // +0x1570 world time one second after the driver stopped boosting, -1 = none; only cleared again (Brake 0x104CA0)
    float         m_pedalRampEnd;           // +0x1574 world time at which the throttle has followed its last change, -1 = none
    float         m_stuckTime;              // +0x1578 seconds until a car that does not get away backs out, -1 = it moves
    float         m_reverseTime;            // +0x157C seconds for which it still backs out, -1 = it does not

    // Header inline; out-of-line copy at 0x001064B0 (this=ESI, force=EAX, point on the stack).
    void ApplyForce(const CVec4 &force, const CVec4 &point)
    {
        m_force = Vec4Add(m_force, force);
        CVec4 t;
        TorqueAt(t, point, force);
        m_torque = Vec4Add(m_torque, t);
    }

    void  ApplyImpulse(const CVec4 &impulse, const CVec4 &point);
    // 0x001205E0 (this=EAX, force=EDI, point on the stack, ret 4; playercarphysics.cpp): adds the force
    // without its torque while the car is in a powerslide to one side, or already turns fast the way the force would turn it.
    void  ApplyForceCapped(const CVec4 &force, const CVec4 &point);
    void  TorqueAt(CVec4 &out, const CVec4 &point, const CVec4 &force) const;
    // Header inline; out-of-line copy at 0x00106600 (this=ECX, return slot=EAX).
    CVec4 GetPosition() const { return m_matrix->row[3]; }
    // 0x0014D0F0 (this=ESI, both on the stack, ret 8; src/audio/trackaudio.cpp): the sounds of the car scraping along the world.
    void  PlayWorldContact(CTrackAudio *audio, float dt);
};
typedef char CheckSize_CCarEntity[sizeof(CCarEntity) == 0x1580 ? 1 : -1];

// The flags of CSlotCar::FireAirRamWithDirection: where the kick acts. Only the two at the centre move the car; the others
// just turn it. The first four count as rams from below, with smoke and fire under the car; so does RAM_LIFT.
enum ERamFlag
{
    RAM_FRONT       = 0x01,
    RAM_REAR        = 0x02,
    RAM_LEFT        = 0x04,
    RAM_RIGHT       = 0x08,
    RAM_LIFT        = 0x10,             // at the centre
    RAM_FRONT_QUIET = 0x20,             // these three without smoke and fire
    RAM_REAR_QUIET  = 0x40,
    RAM_PUSH        = 0x80              // at the centre
};

// The class name under which the two functions that start and kick a wreck are written. It has no members of its own.
struct CSlotCar : public CCarEntity
{
    // 0x0010DD20 (src/vehicle/crashdirector.cpp; this=EBX, crashInfo=EAX, slot=ECX, director and pair on the stack, ret 8).
    // Must keep the order of the parameters, which decides their registers.
    void StartRaceCarCrashing(CB3CrashActionDirector *director, const CSlotContact *pair, int slot, const CRaceResult *crashInfo);
    void FireAirRamWithDirection(int flags, float scale, void *dir);  // 0x00125100 (this=ESI, three stack arguments, ret 0xC; src/traffic/wreckparts.cpp)
};

// A racer slot with its car, 0x30 bytes (0x0064B380).
struct CRacerSlotRec
{
    char      pad00[0x0C];
    CSlotCar *car;                      // +0x0C
    char      pad10[0x30 - 0x10];
};
#define g_playerSlots IN_OBJECT(g_world, 0x3c980, CRacerSlotRec (*)[])  // 0x0064B380 (the same as audio/sound3d.h's g_slotCars)

#endif
