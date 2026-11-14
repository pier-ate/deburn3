// Vehicle physics tuning defaults (config/tu_split.csv tu 386, 0x132950-0x132D10). The values the
// physics uses when a vehicle's cfg doesn't override them. See include/physics/vehicletuning.h.
#include "physics/vehicletuning.h"

// FUNCTION: 0x00132950  (NONMATCHING: best score 30 (esc666 permuter 600 s: m_gear4 = m_gear3 chained, m_accelMultiplier moved up after m_driftTurnMomentumFast: 34 -> 30; esc265: ddc's assignment order, m_gear2 = m_gear1 chained; was 47); left: the last ~30 stores/loads (0x15C..0x1CC) scheduled in a different order. Store scheduling only. Same stores and constants; VC groups stores by constant and the original source order of the assignments is unknown. Field order gets the first 60 instructions; asm order and registration order are worse)
// Called for each of the six records by 0x110280 (eax = record, the loop keeps ECX/EDX live).
void CVehicleTuning::SetDefaults()
{
    m_stats.m_springs.mass = 1000.0f;
    m_stats.m_springs.frontSpringLength = 0.2f;
    m_stats.m_springs.frontSpringForce = 60000.0f;
    m_stats.m_springs.frontSpringDamping = 5000.0f;
    m_stats.m_springs.frontAttachHeight = 0.1f;
    m_stats.m_springs.rearSpringForce = 60000.0f;
    m_stats.m_springs.rearSpringLength = 0.2f;
    m_stats.m_springs.rearSpringDamping = 5000.0f;
    m_stats.m_springs.rearAttachHeight = 0.1f;
    m_stats.m_cfg[0] = 0;
    m_springs.mass = 1000.0f;
    m_springs.frontAttachHeight = 0.1f;
    m_springs.frontSpringForce = 60000.0f;
    m_springs.frontSpringLength = 0.2f;
    m_springs.frontSpringDamping = 5000.0f;
    m_springs.rearSpringLength = 0.2f;
    m_springs.rearSpringForce = 60000.0f;
    m_springs.rearAttachHeight = 0.1f;
    m_springs.rearSpringDamping = 5000.0f;
    m_gearReverse = -1.0f;
    m_gearNeutral = 0.0f;
    m_gear2 = m_gear1 = 5.0f;
    m_gear4 = m_gear3 = 5.0f;
    m_gear5 = 5.0f;
    m_gear6 = 5.0f;
    m_gearFinal = 5.0f;
    m_engineIdleRPM = 1000.0f;
    m_engineChangeUpRPM = 6800.0f;
    m_engineChangeDownRPM = 4200.0f;
    m_engineMaxRPM = 6800.0f;
    m_engineTorque = 630.0f;
    m_enginePeakTorqueRevs = 5000.0f;
    m_engineFallOffTorqueRevs = 6500.0f;
    m_boostKickTorque = 2.0f;
    m_boostKickTime = 1.0f;
    m_dragCoef = 1.9f;
    m_downforceCoef = 0.0f;
    m_x1b8 = 0.0f;
    m_steerDragCoef = 2.0f;
    m_rollBrakeForceHeight = -0.55f;
    m_rollAccelForceHeight = -0.35f;
    m_rollSteerForceHeight = -0.22f;
    m_rollDriftForceHeight = -0.23f;
    m_steerMinAngle = 10.5f;
    m_steerMinVelocity = 23.0f;
    m_steerMaxAngle = 14.0f;
    m_steerMaxVelocity = 12.0f;
    m_steerResponse = 0.158f;
    m_driftSlideMax = 0.85f;
    m_driftSlideMin = 0.75f;
    m_driftTurnMomentumSlow = 800.0f;
    m_driftTurnMomentumFast = 1100.0f;
    m_accelMultiplier = 4.0f;
    m_driftMaxDriftAngle = 45.0f;
    m_lsdmTorque2 = 0.9f;
    m_driftAutoDriftDelay = 0.77f;
    m_brakingFactor = 2.0f;
    m_driftTurnRate = 1.2f;
    m_engineBrakingFactor = -5500.0f;
    m_driftMinDriftSpeed = 65.0f;
    m_lsdmSpeedLimit = 35.0f;
    m_wallCollisionPenalty = 0.99f;
    m_maxSpeedInBoost = 141.0f;
    m_minDriftAngleInAir = 5.0f;
    m_hitSteerAwayTime = 0.3f;
    m_driftMaxSpeedPressure = 0.5f;
    m_lsdmSteeringAngle = 50.0f;
    m_lsdmTorque1 = 1.0f;
    m_x1a8 = 0.8f;
    m_x1ac = 0.0f;
    m_inAirCorkscrewDamping = 0.8f;
    m_hitTotalOutOfControlTime = 1.0f;
    m_hitSteeringMaxAngle = 24.0f;
    m_hitSteeringMaxVelocity = 50.0f;
    m_hitSteeringDragCoef = 0.5f;
}
