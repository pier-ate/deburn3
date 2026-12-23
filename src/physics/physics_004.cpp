// Vehicle physics tuning defaults (config/tu_split.csv tu 386, 0x132950-0x132D10). The values the
// physics uses when a vehicle's cfg doesn't override them. See include/physics/vehicletuning.h.
#include "physics/vehicletuning.h"

// FUNCTION: 0x00132950  (NONMATCHING h12a 30 -> 25: order of the assignments from m_accelMultiplier on, ~6000 climbed orders, build/agent_h12a/o132.py; before: best score 30; f43a: tools/stmtsweep.py (4874 single-statement moves, the first 619 scored in 480 s): none below 30; f5a: 16 more orders of the 17 assignments from m_accelMultiplier to m_x1a8, none below 30. The game's tail keeps 45.0 and 0.9 in XMM5/XMM6 while 1100.0 (XMM4), 2.0, 5.0, 1.0 and zero are still waiting to be stored, then rotates XMM4/5/6 with each load two stores ahead; ours never needs XMM5/XMM6. The game's store order 16c 170 15c 174 1a0 188 19c 1b4 194 17c 178 1a4 1bc 198 180 184 18c 1a8.. as source order scores 37, its load order (1a0 188 170 174 19c 194 17c 178 1a4 1bc, 2.0 / 5.0 stores late, 18c after 184) 33-34, m_accelMultiplier after m_lsdmTorque1 34, after m_lsdmTorque2 30. The .rdata order of the constants (0x3B1750..0x3B17B0) is the reverse of the game's final load order, so it says nothing about the source. Earlier: (esc666 permuter 600 s: m_gear4 = m_gear3 chained, m_accelMultiplier moved up after m_driftTurnMomentumFast: 34 -> 30; esc265: ddc's assignment order, m_gear2 = m_gear1 chained; was 47); left: the last ~30 stores/loads (0x15C..0x1CC) scheduled in a different order. Store scheduling only. Same stores and constants; VC groups stores by constant and the original source order of the assignments is unknown. Field order gets the first 60 instructions; asm order and registration order are worse)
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
    m_engineBrakingFactor = -5500.0f;
    m_driftTurnMomentumFast = 1100.0f;
    m_driftAutoDriftDelay = 0.77f;
    m_accelMultiplier = 4.0f;
    m_lsdmTorque1 = 1.0f;
    m_lsdmTorque2 = 0.9f;
    m_driftMaxDriftAngle = 45.0f;
    m_lsdmSpeedLimit = 35.0f;
    m_brakingFactor = 2.0f;
    m_driftTurnRate = 1.2f;
    m_driftMinDriftSpeed = 65.0f;
    m_wallCollisionPenalty = 0.99f;
    m_maxSpeedInBoost = 141.0f;
    m_minDriftAngleInAir = 5.0f;
    m_hitSteerAwayTime = 0.3f;
    m_driftMaxSpeedPressure = 0.5f;
    m_lsdmSteeringAngle = 50.0f;
    m_x1a8 = 0.8f;
    m_x1ac = 0.0f;
    m_inAirCorkscrewDamping = 0.8f;
    m_hitTotalOutOfControlTime = 1.0f;
    m_hitSteeringMaxAngle = 24.0f;
    m_hitSteeringMaxVelocity = 50.0f;
    m_hitSteeringDragCoef = 0.5f;
}
