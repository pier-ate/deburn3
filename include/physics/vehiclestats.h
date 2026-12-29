// Per-vehicle physics stats read from ../Export/ValueDB/VehiclePhysics/<name>.cfg: an array of
// 0xB0-byte records at 0x00479560 (their number is m_numModels, world/trafficsystem.h). Registered by
// 0x134AC0 and unregistered by 0x134DA0. Names from the ValueDB keys.
#ifndef PHYSICS_VEHICLESTATS_H
#define PHYSICS_VEHICLESTATS_H

#include "core/defs.h"
#include "core/rdataconst.h"

// Mass and suspension: the nine values both CVehicleStats and CVehicleTuning register.
// Nothing calls SetDefaults: CVehicleTuning::SetDefaults and the loading of the traffic models (0x1A1770) write the same numbers out
// in an order of their own. Leave its k5000 (the constant at 0x3A3408) as it is, not a literal 5000.0f.
struct CVehicleSprings
{
    float mass;                         // +0x00 "Physics/Vehicle" "Mass (Kg)"
    float frontAttachHeight;            // +0x04 "Physics/Suspension/Front" "Attatch Height"
    float frontSpringForce;             // +0x08 "Spring Force"
    float frontSpringDamping;           // +0x0C "Spring Damping"
    float frontSpringLength;            // +0x10 "Spring Length"
    float rearSpringForce;              // +0x14 "Physics/Suspension/Rear" "Spring Force"
    float rearSpringDamping;            // +0x18 "Spring Damping"
    float rearSpringLength;             // +0x1C "Spring Length"
    float rearAttachHeight;             // +0x20 "Attatch Height"

    void SetDefaults()
    {
        mass = 1000.0f;
        frontAttachHeight = 0.1f;
        frontSpringForce = 60000.0f;
        frontSpringDamping = k5000;
        frontSpringLength = 0.2f;
        rearSpringForce = 60000.0f;
        rearSpringDamping = k5000;
        rearSpringLength = 0.2f;
        rearAttachHeight = 0.1f;
    }
};

// The weight and springs of one kind of traffic vehicle. They count only when it is hit and becomes a wreck: before that traffic
// is moved along its lane without any physics. (Racers have a CVehicleTuning, which begins with the same fields.)
struct CVehicleStats                    // 0xB0 bytes
{
    char  m_cfg[0x80];                  // +0x00 "../Export/ValueDB/VehiclePhysics/%s.cfg"
    CgsID m_id;                         // +0x80
    CVehicleSprings m_springs;          // +0x88
    char  m_padAC[0xB0 - 0xAC];

    void Register(CgsID id);            // 0x134AC0 (vehiclephysics; this=EAX)
    void Unregister();                  // 0x134DA0 (this=EAX)
};
typedef char CheckSize_CVehicleStats[sizeof(CVehicleStats) == 0xB0 ? 1 : -1];

extern CVehicleStats g_vehicleStats[];  // 0x00479560

#endif
