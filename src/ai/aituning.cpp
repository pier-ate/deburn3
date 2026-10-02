// AI tuning defaults (config/tu_split.csv tu 460, 0x16AFD0-0x16C370): one function, called once at
// start-up (0x16538) on g_aiTuning. It sets every default and then registers the 73 values with the
// ValueDB (../Export/ValueDB/AI/defaults.cfg).
#include "core/valuedb.h"
#include "ai/aituning.h"

const char *g_aiTuningGroups[10] = {                // 0x003F7294
    "AI/Arbitrator", "AI/Avoidance", "AI/Target", "AI/Car", "AI/Cars", "AI/Tracks", "AI/Driver",
    "AI/Aggressive Driving", "AI/Aggressive Driving/Slam", "AI/Aggressive Driving/Reactions",
};
const char *g_aiTuningCfg = "../Export/ValueDB/AI/defaults.cfg";    // 0x003F72BC

// An int variable: registered by hand (0x1AEDB0 plus the entry set-up), inlined at each use.
// TODO(merge): the same helper is in src/input/rumbletuning.cpp; it belongs in core/valuedb.h.
static inline void RegisterInt(int *var, const char *name, const char *group, const char *cfg)
{
    CValueRegistry *r = &g_valueDB->m_registry;
    CValueEntry *e = r->Register(name, group, cfg, 0);
    e->type = VALUE_INT;
    e->var = var;
    e->count = 0;
    *(int *)&e->min = 0;
    *(int *)&e->max = 0;
    r->Apply(e);
    if (r->IsFileEnabled(cfg) == true) {
        r->Notify(e);
    } else {
        e->type = VALUE_FREE;
        r->m_count--;
    }
}

// FUNCTION: 0x0016afd0  (NONMATCHING: only the order of the flags/name register loads before each RegisterFloat call differs; it matches byte for byte once RegisterFloat is declared (name, group, var, cfg, min, max, count, flags), see docs/research/wave3-gameplay.md)
void CAITuning::Init()
{
    m_outRangeSpeedDecreaseRate = 60.0f;
    m_maxDesDirAngleChangeOOR = 1.0f;
    m_angleWantMinSpd = 38.400002f;
    m_topSpeedMps = 80.0f;
    m_minSpeedMps = 10.0f;
    m_carAtAffectsSteering = 0.2f;
    m_angleDriftStarted = 15.0f;
    m_maxLock180XDegrees = 6.0f;
    m_driftMaxLock180XDegrees = 4.0f;
    m_riskThreshold = 4.0f;
    m_totalRiskThreshold = 4.0f;
    m_currentRiskThreshold = 4.0f;
    m_cornerRiskThreshold = 4.0f;
    m_totalCornerRiskThreshold = 4.0f;
    m_currentCornerRiskThreshold = 4.0f;
    m_avoidLookAheadDistRacecars = 10.0f;
    m_avoidSoftNoGoOffsetTime = 1.5f;
    m_avoidSoftNoGoOffsetDistance = 75.0f;
    m_extraSoftNoGoOffsetDistFuture = 20.0f;
    m_extraSoftNoGoOffsetTimeFuture = 0.5f;
    m_hardNoGoOffsetTime = 0.0f;
    m_hardNoGoOffsetDistance = 200.0f;
    m_distanceDiscardFatallyCollidingRacecar = 40.0f;
    m_vertDistDiscardTrafficRacecars = 5.0f;
    m_dtBetweenEndVehicle = 0.5f;
    m_speedCarLt10mAway = 10.0f;
    m_speedCarLt20mAway = 25.0f;
    m_speedCarLt30mAway = 40.0f;
    m_speedRiskGt095 = 10.0f;
    m_speedRiskGt09 = 30.0f;
    m_avoidSteeringFactor = 4.0f;
    m_aggressionTimeVariationFactor = 1.0f;
    m_aggressionDistVariationFactor = 10.0f;
    m_aggressionTimeVariationOffset = 2.0f;
    m_aggressionDistVariationOffset = 10.0f;
    m_distToBrakeSpeedFactor = 0.44f;
    m_driftSpeedThreshold = 30.0f;
    m_distUpdateTargetPos = 0.4f;
    m_perpDistUpdateTargetPos = 0.1f;
    m_cornerRadiusGiveMaxOffsetPos = 300.0f;
    m_timeUntilHitApexDriftingSeconds = 0.0f;
    m_cornerStartSegments = 0;
    m_cornerStartSegmentsDrifting = 5;
    m_cornerExtraSegments = 0;
    m_cornerExtraSegmentsDrifting = 0;
    m_farAwayFromTrueApexMove = 0.0f;
    m_closeTargetCarProperSpeedMatching = 10.0f;
    m_maximumDistanceFromPlayerStickySpeed = 10.0f;
    m_maximumDiffenceSpeedsStickySpeedMatching = 40.0f;
    m_minAggressionAttacking = 0.0f;
    m_maxTimeWaitBetweenAttacksSeconds = 2.0f;
    m_minTimeWaitBetweenAttacksSeconds = 0.5f;
    m_maxDistanceApartBeginAttackingAhead = 25.0f;
    m_maxDistanceApartBeginAttackingBehind = 50.0f;
    m_minTargetSpeedConsiderAttackingMph = 60.0f;
    m_slowerThanPlayerDriveWhileSpeed = 0.95f;
    m_farFrontBoostSpeedMatchingPlayer = 30.0f;
    m_extraDistanceFrontBoostRelativeAggression = -22.5f;
    m_aggressionStartDelay = 7.0f;
    m_longAfterHittingSomethingDisableImmunity = 3.0f;
    m_minTimeTryBlockSeconds = 3.0f;
    m_maxTimeTryBlockSeconds = 15.0f;
    m_maxDistanceAheadBlockingMeters = 15.0f;
    m_preferredCarSeparationGettingIntoSlam = 4.0f;
    m_maxTimeTryGetIntoSlamming = 30.0f;
    m_maxDistanceBetweenCarsAheadMeters = 5.0f;
    m_maxDifferenceSpeedsMPH = 10.0f;
    m_steerOutDistanceMeters = 1.0f;
    m_steerOutTimeSeconds = 0.25f;
    m_slamTimeSeconds = 3.0f;
    m_maxCosAngleOffLaneStop = 0.8f;
    m_soonAfterStartingSlamAICar = 0.1f;
    m_longRubbedAICarGoesBlind = 1.0f;

    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[3], "Out of range speed decrease rate", &m_outRangeSpeedDecreaseRate, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[3], "Max desDir angle change OOR", &m_maxDesDirAngleChangeOOR, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[3], "Angle you want min spd at", &m_angleWantMinSpd, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[3], "Top speed mps", &m_topSpeedMps, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[3], "Min speed mps", &m_minSpeedMps, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[3], "How much carAt affects steering", &m_carAtAffectsSteering, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[3], "Angle at which drift is started", &m_angleDriftStarted, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[3], "Max lock at 180 x degrees", &m_maxLock180XDegrees, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[3], "Drift Max lock at 180 x degrees", &m_driftMaxLock180XDegrees, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[0], "Risk threshold", &m_riskThreshold, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[0], "Total risk threshold", &m_totalRiskThreshold, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[0], "Current risk threshold", &m_currentRiskThreshold, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[0], "Corner Risk threshold", &m_cornerRiskThreshold, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[0], "Total corner risk threshold", &m_totalCornerRiskThreshold, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[0], "Current corner risk threshold", &m_currentCornerRiskThreshold, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "AVOID: LookAhead dist racecars", &m_avoidLookAheadDistRacecars, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "AVOID: Soft No Go offset time", &m_avoidSoftNoGoOffsetTime, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "AVOID: Soft No Go offset distance", &m_avoidSoftNoGoOffsetDistance, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "Extra softNoGo offset dist for future", &m_extraSoftNoGoOffsetDistFuture, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "Extra softNoGo offset time for future", &m_extraSoftNoGoOffsetTimeFuture, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "Hard No Go offset time", &m_hardNoGoOffsetTime, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "Hard No Go offset distance", &m_hardNoGoOffsetDistance, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "Distance to discard fatally colliding racecar", &m_distanceDiscardFatallyCollidingRacecar, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "Vert dist to discard traffic and racecars", &m_vertDistDiscardTrafficRacecars, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "dt between start and end vehicle", &m_dtBetweenEndVehicle, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "Speed when car is <10m away", &m_speedCarLt10mAway, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "Speed when car is <20m away", &m_speedCarLt20mAway, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "Speed when car is <30m away", &m_speedCarLt30mAway, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "Speed when risk is >0.95", &m_speedRiskGt095, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "Speed when risk is >0.9", &m_speedRiskGt09, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "Steering factor big=>extreme", &m_avoidSteeringFactor, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "Aggression time variation factor", &m_aggressionTimeVariationFactor, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "Aggression dist variation factor", &m_aggressionDistVariationFactor, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "Aggression time variation offset", &m_aggressionTimeVariationOffset, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[1], "Aggression dist variation offset", &m_aggressionDistVariationOffset, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[2], "Dist to brake speed factor big=>fast", &m_distToBrakeSpeedFactor, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[2], "Drift speed threshold", &m_driftSpeedThreshold, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[2], "Dist to update target pos", &m_distUpdateTargetPos, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[2], "Perp dist to update target pos", &m_perpDistUpdateTargetPos, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[2], "Corner radius to give max offset pos", &m_cornerRadiusGiveMaxOffsetPos, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[2], "Time until we hit the apex at which to start drifting (seconds)", &m_timeUntilHitApexDriftingSeconds, g_aiTuningCfg, 0.0f, 0.0f, 0);
    RegisterInt(&m_cornerStartSegments, "Number of segments to extend the start of any corner", g_aiTuningGroups[2], g_aiTuningCfg);
    RegisterInt(&m_cornerExtraSegments, "Max. number of extra segments to extend the corner based on your speed", g_aiTuningGroups[2], g_aiTuningCfg);
    RegisterInt(&m_cornerStartSegmentsDrifting, "Number of segments to extend the start of any corner (when drifting)", g_aiTuningGroups[2], g_aiTuningCfg);
    RegisterInt(&m_cornerExtraSegmentsDrifting, "Max. number of extra segments to extend the corner based on your speed (when drifting)", g_aiTuningGroups[2], g_aiTuningCfg);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[2], "How far away from the true apex to move the apex point of a corner when drifting (meters)", &m_farAwayFromTrueApexMove, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[6], "How close the target car must be to start proper speed matching (meters)", &m_closeTargetCarProperSpeedMatching, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[6], "Maximum distance from player to start doing sticky speed matching (metres)", &m_maximumDistanceFromPlayerStickySpeed, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[6], "Maximum diffence in speeds for sticky speed matching (MPH)", &m_maximumDiffenceSpeedsStickySpeedMatching, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(2, g_aiTuningGroups[7], "Min. aggression before we start attacking", &m_minAggressionAttacking, g_aiTuningCfg, 0.0f, 1.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[7], "Min. time to wait between attacks (seconds)", &m_minTimeWaitBetweenAttacksSeconds, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[7], "Max. time to wait between attacks (seconds)", &m_maxTimeWaitBetweenAttacksSeconds, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[7], "Max. distance apart to begin attacking when ahead of target (meters)", &m_maxDistanceApartBeginAttackingAhead, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[7], "Max. distance apart to begin attacking when behind of target (meters)", &m_maxDistanceApartBeginAttackingBehind, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[7], "Min. target speed to consider attacking (mph)", &m_minTargetSpeedConsiderAttackingMph, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[7], "How much slower than the player to drive while speed matching to attack position", &m_slowerThanPlayerDriveWhileSpeed, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[7], "How far in front to boost when speed matching the player", &m_farFrontBoostSpeedMatchingPlayer, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[7], "Extra distance in front to boost relative to aggression (meters)", &m_extraDistanceFrontBoostRelativeAggression, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[7], "How long to wait at the start of the race before doing aggressive driving (seconds)", &m_aggressionStartDelay, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[7], "How long after hitting something to disable immunity (seconds)", &m_longAfterHittingSomethingDisableImmunity, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[8], "Min time to try and block you for (seconds)", &m_minTimeTryBlockSeconds, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[8], "Max time to try and block you for (seconds)", &m_maxTimeTryBlockSeconds, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[8], "Max distance ahead to start blocking you (meters)", &m_maxDistanceAheadBlockingMeters, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[8], "Preferred car separation when getting into slam position (meters)", &m_preferredCarSeparationGettingIntoSlam, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[8], "Max. time to try and get into slamming position (seconds)", &m_maxTimeTryGetIntoSlamming, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[8], "Max. distance between cars, when ahead (meters)", &m_maxDistanceBetweenCarsAheadMeters, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[8], "Max. difference in speeds (MPH)", &m_maxDifferenceSpeedsMPH, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[8], "Steer out distance (meters)", &m_steerOutDistanceMeters, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[8], "Steer out time (seconds)", &m_steerOutTimeSeconds, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[8], "Slam time (seconds)", &m_slamTimeSeconds, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[8], "Max. cos angle off lane to stop attack", &m_maxCosAngleOffLaneStop, g_aiTuningCfg, 0.0f, 0.0f, 0);
    g_valueDB->m_registry.RegisterFloat(2, g_aiTuningGroups[8], "How soon after starting to slam is the AI car committed and can't stop", &m_soonAfterStartingSlamAICar, g_aiTuningCfg, 0.0f, 1.0f, 0);
    g_valueDB->m_registry.RegisterFloat(0, g_aiTuningGroups[9], "How long a rubbed AI car goes blind for (seconds)", &m_longRubbedAICarGoesBlind, g_aiTuningCfg, 0.0f, 0.0f, 0);
}
