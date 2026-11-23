// Per-vehicle physics stats read from ../Export/ValueDB/VehiclePhysics/<name>.cfg: an array of
// 0xB0-byte records at 0x00479560 (the count is a byte at 0x60EA00+0x34450). Registered by
// 0x134AC0 and unregistered by 0x134DA0. Names from the ValueDB keys.
#ifndef PHYSICS_VEHICLESTATS_H
#define PHYSICS_VEHICLESTATS_H

#include "core/defs.h"
#include "core/rdataconst.h"            // g_k3A3408 (5000.0f)

// Mass and suspension: the nine values both CVehicleStats and CVehicleTuning register.
// SetDefaults reads the damping default from the named constant 0x3A3408 (f39d): the game's inlined copy in
// CB3TrafficSystem::UpdateLoad loads it at 0x1A1770, and all 12 game users of 5000.0 read that one object. With
// a literal here the whole-program link represents 5000.0 by a pool literal (UpdateLoad is the first function
// compiled that uses the value) and re-routes every named read to it (CBreakerState::AwardTotal 0x17DBE0).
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
        frontSpringDamping = g_k3A3408;
        frontSpringLength = 0.2f;
        rearSpringForce = 60000.0f;
        rearSpringDamping = g_k3A3408;
        rearSpringLength = 0.2f;
        rearAttachHeight = 0.1f;
    }
};

struct CVehicleStats                    // 0xB0 bytes
{
    char  m_cfg[0x80];                  // +0x00 "../Export/ValueDB/VehiclePhysics/%s.cfg"
    CgsID m_id;                         // +0x80
    CVehicleSprings m_springs;          // +0x88
    char  m_padAC[0xB0 - 0xAC];

    void Register(CgsID id);            // 0x134AC0 (vehiclephysics; this=EAX)
    void Unregister();                  // 0x134DA0 (physics_005; this=EAX)
};
typedef char CheckSize_CVehicleStats[sizeof(CVehicleStats) == 0xB0 ? 1 : -1];

extern CVehicleStats g_vehicleStats[];  // 0x00479560

#endif
