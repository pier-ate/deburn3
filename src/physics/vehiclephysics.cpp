// Vehicle physics tuning registration (config/tu_split.csv tu 387, 0x132D10-0x134DA0).
// Decompiled so far: Unregister. Not yet: Register 0x132D10 (64 RegisterFloat calls with
// sprintf'd groups), the copy into the car 0x134710 and CVehicleStats::Register 0x134AC0.
#include "physics/vehicletuning.h"
#include "core/valuedb.h"
#include "core/maths.h"
#include "cg1/cgsid.h"
#include <stdio.h>
#include "vehicle/vehiclesim.h"

// FUNCTION: 0x00133ec0
// The counterpart of Register (0x132D10), in the same order. Caller 0x11A8D6 (car teardown).
void CVehicleTuning::Unregister()
{
    UnregisterValue(&m_springs.mass);
    UnregisterValue(&m_springs.frontAttachHeight);
    UnregisterValue(&m_springs.frontSpringLength);
    UnregisterValue(&m_springs.frontSpringForce);
    UnregisterValue(&m_springs.frontSpringDamping);
    UnregisterValue(&m_springs.rearAttachHeight);
    UnregisterValue(&m_springs.rearSpringLength);
    UnregisterValue(&m_springs.rearSpringForce);
    UnregisterValue(&m_springs.rearSpringDamping);
    UnregisterValue(&m_rollBrakeForceHeight);
    UnregisterValue(&m_rollAccelForceHeight);
    UnregisterValue(&m_rollSteerForceHeight);
    UnregisterValue(&m_rollDriftForceHeight);
    UnregisterValue(&m_lsdmSpeedLimit);
    UnregisterValue(&m_lsdmSteeringAngle);
    UnregisterValue(&m_lsdmTorque1);
    UnregisterValue(&m_lsdmTorque2);
    UnregisterValue(&m_dragCoef);
    UnregisterValue(&m_downforceCoef);
    UnregisterValue(&m_wallCollisionPenalty);
    UnregisterValue(&m_accelMultiplier);
    UnregisterValue(&m_brakingFactor);
    UnregisterValue(&m_engineBrakingFactor);
    UnregisterValue(&m_maxSpeedInBoost);
    UnregisterValue(&m_minDriftAngleInAir);
    UnregisterValue(&m_inAirCorkscrewDamping);
    UnregisterValue(&m_engineTorque);
    UnregisterValue(&m_enginePeakTorqueRevs);
    UnregisterValue(&m_engineFallOffTorqueRevs);
    UnregisterValue(&m_engineIdleRPM);
    UnregisterValue(&m_engineMaxRPM);
    UnregisterValue(&m_engineChangeDownRPM);
    UnregisterValue(&m_engineChangeUpRPM);
    UnregisterValue(&m_gearReverse);
    UnregisterValue(&m_gearNeutral);
    UnregisterValue(&m_gear1);
    UnregisterValue(&m_gear2);
    UnregisterValue(&m_gear3);
    UnregisterValue(&m_gear4);
    UnregisterValue(&m_gear5);
    UnregisterValue(&m_gear6);
    UnregisterValue(&m_gearFinal);
    UnregisterValue(&m_boostKickTorque);
    UnregisterValue(&m_boostKickTime);
    UnregisterValue(&m_steerMinAngle);
    UnregisterValue(&m_steerMaxAngle);
    UnregisterValue(&m_steerMinVelocity);
    UnregisterValue(&m_steerMaxVelocity);
    UnregisterValue(&m_steerResponse);
    UnregisterValue(&m_steerDragCoef);
    UnregisterValue(&m_driftSlideMax);
    UnregisterValue(&m_driftSlideMin);
    UnregisterValue(&m_driftTurnMomentumSlow);
    UnregisterValue(&m_driftTurnMomentumFast);
    UnregisterValue(&m_driftAutoDriftDelay);
    UnregisterValue(&m_driftTurnRate);
    UnregisterValue(&m_driftMinDriftSpeed);
    UnregisterValue(&m_driftMaxSpeedPressure);
    UnregisterValue(&m_driftMaxDriftAngle);
    UnregisterValue(&m_hitSteerAwayTime);
    UnregisterValue(&m_hitTotalOutOfControlTime);
    UnregisterValue(&m_hitSteeringMaxAngle);
    UnregisterValue(&m_hitSteeringMaxVelocity);
    UnregisterValue(&m_hitSteeringDragCoef);
}

// FUNCTION: 0x00134710 CopyTuning (NONMATCHING wheel loop: ESI/EDI roles swapped (game ptr=ESI, value=EDI); tried: index form, pointer walk, value local before/inside loop, typed wheel pointer)
// Copies the registered tuning record into the car's physics state (car=EAX, record=ECX). The car view is
// CVehicle's provisional layout, so the fields are addressed by dword index (byte offset / 4).
void CopyTuning(CVehicle *car, CVehicleTuning *record)
{
    int *d = (int *)car;
    const int *s = (const int *)record;
    d[0x7C] = s[0x2E];
    d[0x32B] = s[0x32];
    d[0x32A] = s[0x30];
    d[0x329] = s[0x31];
    d[0x328] = s[0x2F];
    d[0x32F] = s[0x35];
    d[0x32E] = s[0x33];
    d[0x32D] = s[0x34];
    d[0x32C] = s[0x36];
    for (int i = 0; i < car->m_numWheels; i++) {
        int *wheelVar = (int *)((char *)&car->m_wheels[i] + 0x24);
        *wheelVar = (i < 2) ? d[0xCA0 / 4] : d[0xCB0 / 4];
    }
    d[0x512] = s[0x38];
    d[0x513] = s[0x39];
    d[0x514] = s[0x3A];
    d[0x515] = s[0x3B];
    d[0x516] = s[0x3C];
    d[0x517] = s[0x3D];
    d[0x518] = s[0x3E];
    d[0x519] = s[0x3F];
    d[0x51A] = s[0x40];
    d[0x51B] = s[0x41];
    d[0x51C] = s[0x42];
    d[0x51D] = s[0x43];
    d[0x520] = s[0x46];
    d[0x521] = s[0x47];
    ((float *)d)[0x148C / 4] = ((const float *)s)[0x120 / 4] * 0.10471976f;
    ((float *)d)[0x1490 / 4] = ((const float *)s)[0x124 / 4] * 0.10471976f;
    d[0x525] = s[0x4A];
    d[0x526] = s[0x4B];
    d[0x4D8] = s[0x4C];
    d[0x4D9] = s[0x4D];
    d[0x4DA] = s[0x4E];
    d[0x4DB] = s[0x4F];
    d[0x4DC] = s[0x50];
    d[0x4DD] = s[0x51];
    d[0x4DE] = s[0x52];
    d[0x4DF] = s[0x53];
    d[0x4E0] = s[0x54];
    d[0x4E1] = s[0x55];
    d[0x4E2] = s[0x56];
    d[0x4E3] = s[0x57];
    d[0x4E4] = s[0x58];
    d[0x4E5] = s[0x59];
    d[0x4E6] = s[0x5A];
    d[0x4E7] = s[0x5B];
    d[0x4E8] = s[0x5C];
    d[0x4E9] = s[0x5D];
    d[0x4EA] = s[0x5E];
    d[0x4EB] = s[0x5F];
    d[0x4EC] = s[0x60];
    d[0x4ED] = s[0x61];
    d[0x4EE] = s[0x62];
    d[0x4EF] = s[0x63];
    d[0x4F0] = s[0x64];
    d[0x4F1] = s[0x65];
    d[0x4F2] = s[0x66];
    d[0x4F3] = s[0x67];
    const float degToRad = 0.017453292f;
    ((float *)d)[0x13D0 / 4] = Cos(((const float *)s)[0x1A0 / 4] * degToRad);
    d[0x4F5] = s[0x69];
    ((float *)d)[0x13DC / 4] = Cos((90.0f - ((const float *)s)[0x1B4 / 4]) * degToRad);
    d[0x4F6] = s[0x6C];
    d[0x4F8] = s[0x6F];
    d[0x4F9] = s[0x70];
    d[0x4FA] = s[0x71];
    d[0x4FB] = s[0x72];
    d[0x4FC] = s[0x73];
}

// FUNCTION: 0x00134ac0
// Registers one vehicle's mass and suspension values (the same nine CVehicleTuning::Register adds) under
// ../Export/ValueDB/VehiclePhysics/<id>.cfg. Caller 0x1A17C4 (this=EAX, id on the stack, ret 8).
void CVehicleStats::Register(CgsID id)
{
    char name[16];
    char key[0x80];

    // CgsIDToTrimmedString, inlined.
    CgsIDToString(id, name);
    for (char *p = &name[CGSID_MAX_CHARS - 1]; *p == ' ' && p >= name; p--)
        *p = 0;

    sprintf(m_cfg, "../Export/ValueDB/VehiclePhysics/%s.cfg", name);
    m_id = id;

    sprintf(key, "%s/%s", name, "Physics/Vehicle");
    g_valueDB->m_registry.RegisterFloat("Mass (Kg)", "Physics/Vehicle", &m_springs.mass, m_cfg, 0.0f, 0.0f, 0, 0);

    sprintf(key, "%s/%s", name, "Physics/Suspension/Front");
    g_valueDB->m_registry.RegisterFloat("Attatch Height", "Physics/Suspension/Front", &m_springs.frontAttachHeight, m_cfg, 0.0f, 0.0f, 0, 0);
    sprintf(key, "%s/%s", name, "Physics/Suspension/Front");
    g_valueDB->m_registry.RegisterFloat("Spring Length", "Physics/Suspension/Front", &m_springs.frontSpringLength, m_cfg, 0.0f, 0.0f, 0, 0);
    sprintf(key, "%s/%s", name, "Physics/Suspension/Front");
    g_valueDB->m_registry.RegisterFloat("Spring Force", "Physics/Suspension/Front", &m_springs.frontSpringForce, m_cfg, 0.0f, 0.0f, 0, 0);
    sprintf(key, "%s/%s", name, "Physics/Suspension/Front");
    g_valueDB->m_registry.RegisterFloat("Spring Damping", "Physics/Suspension/Front", &m_springs.frontSpringDamping, m_cfg, 0.0f, 0.0f, 0, 0);

    sprintf(key, "%s/%s", name, "Physics/Suspension/Rear");
    g_valueDB->m_registry.RegisterFloat("Attatch Height", "Physics/Suspension/Rear", &m_springs.rearAttachHeight, m_cfg, 0.0f, 0.0f, 0, 0);
    sprintf(key, "%s/%s", name, "Physics/Suspension/Rear");
    g_valueDB->m_registry.RegisterFloat("Spring Length", "Physics/Suspension/Rear", &m_springs.rearSpringLength, m_cfg, 0.0f, 0.0f, 0, 0);
    sprintf(key, "%s/%s", name, "Physics/Suspension/Rear");
    g_valueDB->m_registry.RegisterFloat("Spring Force", "Physics/Suspension/Rear", &m_springs.rearSpringForce, m_cfg, 0.0f, 0.0f, 0, 0);
    sprintf(key, "%s/%s", name, "Physics/Suspension/Rear");
    g_valueDB->m_registry.RegisterFloat("Spring Damping", "Physics/Suspension/Rear", &m_springs.rearSpringDamping, m_cfg, 0.0f, 0.0f, 0, 0);
}
