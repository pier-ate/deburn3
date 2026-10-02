// Vehicle physics tuning registration (config/tu_split.csv tu 387, 0x132D10-0x134DA0).
// Decompiled so far: Unregister. Not yet: Register 0x132D10 (64 RegisterFloat calls with
// sprintf'd groups), the copy into the car 0x134710 and CVehicleStats::Register 0x134AC0.
#include "physics/vehicletuning.h"
#include "physics/valuedb.h"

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
