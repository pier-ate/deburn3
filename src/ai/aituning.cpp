// AI tuning defaults (0x16AFD0): one function, called once at start-up (0x16538) on g_aiTuning. It sets every
// default and then registers the 73 values with the ValueDB (../Export/ValueDB/AI/defaults.cfg).
#include "core/valuedb.h"
#include "ai/aituning.h"
#include "core/rdataconst.h"

const char *g_aiTuningGroups[10] = {                // 0x003F7294
    "AI/Arbitrator", "AI/Avoidance", "AI/Target", "AI/Car", "AI/Cars", "AI/Tracks", "AI/Driver",
    "AI/Aggressive Driving", "AI/Aggressive Driving/Slam", "AI/Aggressive Driving/Reactions",
};
const char *g_aiTuningCfg = "../Export/ValueDB/AI/defaults.cfg";    // 0x003F72BC

// An int variable: registered by hand (0x1AEDB0 plus the entry set-up), inlined at each use.
// The same helper is in src/input/rumbletuning.cpp; it belongs in core/valuedb.h. Must be __forceinline.
static __forceinline void RegisterInt(int *var, const char *name, const char *group, const char *cfg)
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

// FUNCTION: 0x0016afd0
// Sets the default of every tuning value of the AI, then registers each with the value database under the name that says what
// it is, which replaces the default by the value from Data/vdb.xml. RegisterFloat's parameters must stay in the order (name,
// group, var, cfg, min, max, count, flags).
void CAITuning::Init()
{
    m_outRangeSpeedDecreaseRate = 60.0f;
    m_maxDesDirAngleChangeOOR = 1.0f;
    m_angleWantMinSpd = 38.400002f;
    m_topSpeedMps = 80.0f;
    m_minSpeedMps = kTen;
    m_carAtAffectsSteering = kFifth;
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
    m_extraSoftNoGoOffsetDistFuture = kTwenty;
    m_extraSoftNoGoOffsetTimeFuture = 0.5f;
    m_hardNoGoOffsetTime = 0.0f;
    m_hardNoGoOffsetDistance = k200;
    m_distanceDiscardFatallyCollidingRacecar = 40.0f;
    m_vertDistDiscardTrafficRacecars = 5.0f;
    m_dtBetweenEndVehicle = 0.5f;
    m_speedCarLt10mAway = 10.0f;
    m_speedCarLt20mAway = kTwentyFive;
    m_speedCarLt30mAway = 40.0f;
    m_speedRiskGt095 = 10.0f;
    m_speedRiskGt09 = kThirty;
    m_avoidSteeringFactor = 4.0f;
    m_aggressionTimeVariationFactor = 1.0f;
    m_aggressionDistVariationFactor = 10.0f;
    m_aggressionTimeVariationOffset = 2.0f;
    m_aggressionDistVariationOffset = 10.0f;
    m_distToBrakeSpeedFactor = 0.44f;
    m_driftSpeedThreshold = 30.0f;
    m_distUpdateTargetPos = 0.4f;
    m_perpDistUpdateTargetPos = kTenth;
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
    m_maxDistanceApartBeginAttackingAhead = kTwentyFive;
    m_maxDistanceApartBeginAttackingBehind = 50.0f;
    m_minTargetSpeedConsiderAttackingMph = 60.0f;
    m_slowerThanPlayerDriveWhileSpeed = kPoint95;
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
    m_maxCosAngleOffLaneStop = kPoint8;
    m_soonAfterStartingSlamAICar = kTenth;
    m_longRubbedAICarGoesBlind = 1.0f;

    g_valueDB->m_registry.RegisterFloat("Out of range speed decrease rate", g_aiTuningGroups[3], &m_outRangeSpeedDecreaseRate, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max desDir angle change OOR", g_aiTuningGroups[3], &m_maxDesDirAngleChangeOOR, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Angle you want min spd at", g_aiTuningGroups[3], &m_angleWantMinSpd, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Top speed mps", g_aiTuningGroups[3], &m_topSpeedMps, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min speed mps", g_aiTuningGroups[3], &m_minSpeedMps, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("How much carAt affects steering", g_aiTuningGroups[3], &m_carAtAffectsSteering, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Angle at which drift is started", g_aiTuningGroups[3], &m_angleDriftStarted, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max lock at 180 x degrees", g_aiTuningGroups[3], &m_maxLock180XDegrees, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Drift Max lock at 180 x degrees", g_aiTuningGroups[3], &m_driftMaxLock180XDegrees, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Risk threshold", g_aiTuningGroups[0], &m_riskThreshold, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Total risk threshold", g_aiTuningGroups[0], &m_totalRiskThreshold, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Current risk threshold", g_aiTuningGroups[0], &m_currentRiskThreshold, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Corner Risk threshold", g_aiTuningGroups[0], &m_cornerRiskThreshold, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Total corner risk threshold", g_aiTuningGroups[0], &m_totalCornerRiskThreshold, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Current corner risk threshold", g_aiTuningGroups[0], &m_currentCornerRiskThreshold, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("AVOID: LookAhead dist racecars", g_aiTuningGroups[1], &m_avoidLookAheadDistRacecars, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("AVOID: Soft No Go offset time", g_aiTuningGroups[1], &m_avoidSoftNoGoOffsetTime, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("AVOID: Soft No Go offset distance", g_aiTuningGroups[1], &m_avoidSoftNoGoOffsetDistance, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Extra softNoGo offset dist for future", g_aiTuningGroups[1], &m_extraSoftNoGoOffsetDistFuture, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Extra softNoGo offset time for future", g_aiTuningGroups[1], &m_extraSoftNoGoOffsetTimeFuture, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Hard No Go offset time", g_aiTuningGroups[1], &m_hardNoGoOffsetTime, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Hard No Go offset distance", g_aiTuningGroups[1], &m_hardNoGoOffsetDistance, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Distance to discard fatally colliding racecar", g_aiTuningGroups[1], &m_distanceDiscardFatallyCollidingRacecar, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Vert dist to discard traffic and racecars", g_aiTuningGroups[1], &m_vertDistDiscardTrafficRacecars, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("dt between start and end vehicle", g_aiTuningGroups[1], &m_dtBetweenEndVehicle, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Speed when car is <10m away", g_aiTuningGroups[1], &m_speedCarLt10mAway, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Speed when car is <20m away", g_aiTuningGroups[1], &m_speedCarLt20mAway, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Speed when car is <30m away", g_aiTuningGroups[1], &m_speedCarLt30mAway, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Speed when risk is >0.95", g_aiTuningGroups[1], &m_speedRiskGt095, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Speed when risk is >0.9", g_aiTuningGroups[1], &m_speedRiskGt09, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Steering factor big=>extreme", g_aiTuningGroups[1], &m_avoidSteeringFactor, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Aggression time variation factor", g_aiTuningGroups[1], &m_aggressionTimeVariationFactor, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Aggression dist variation factor", g_aiTuningGroups[1], &m_aggressionDistVariationFactor, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Aggression time variation offset", g_aiTuningGroups[1], &m_aggressionTimeVariationOffset, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Aggression dist variation offset", g_aiTuningGroups[1], &m_aggressionDistVariationOffset, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Dist to brake speed factor big=>fast", g_aiTuningGroups[2], &m_distToBrakeSpeedFactor, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Drift speed threshold", g_aiTuningGroups[2], &m_driftSpeedThreshold, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Dist to update target pos", g_aiTuningGroups[2], &m_distUpdateTargetPos, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Perp dist to update target pos", g_aiTuningGroups[2], &m_perpDistUpdateTargetPos, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Corner radius to give max offset pos", g_aiTuningGroups[2], &m_cornerRadiusGiveMaxOffsetPos, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Time until we hit the apex at which to start drifting (seconds)", g_aiTuningGroups[2], &m_timeUntilHitApexDriftingSeconds, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    RegisterInt(&m_cornerStartSegments, "Number of segments to extend the start of any corner", g_aiTuningGroups[2], g_aiTuningCfg);
    RegisterInt(&m_cornerExtraSegments, "Max. number of extra segments to extend the corner based on your speed", g_aiTuningGroups[2], g_aiTuningCfg);
    RegisterInt(&m_cornerStartSegmentsDrifting, "Number of segments to extend the start of any corner (when drifting)", g_aiTuningGroups[2], g_aiTuningCfg);
    RegisterInt(&m_cornerExtraSegmentsDrifting, "Max. number of extra segments to extend the corner based on your speed (when drifting)", g_aiTuningGroups[2], g_aiTuningCfg);
    g_valueDB->m_registry.RegisterFloat("How far away from the true apex to move the apex point of a corner when drifting (meters)", g_aiTuningGroups[2], &m_farAwayFromTrueApexMove, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("How close the target car must be to start proper speed matching (meters)", g_aiTuningGroups[6], &m_closeTargetCarProperSpeedMatching, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Maximum distance from player to start doing sticky speed matching (metres)", g_aiTuningGroups[6], &m_maximumDistanceFromPlayerStickySpeed, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Maximum diffence in speeds for sticky speed matching (MPH)", g_aiTuningGroups[6], &m_maximumDiffenceSpeedsStickySpeedMatching, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min. aggression before we start attacking", g_aiTuningGroups[7], &m_minAggressionAttacking, g_aiTuningCfg, 0.0f, 1.0f, 0, 2);
    g_valueDB->m_registry.RegisterFloat("Min. time to wait between attacks (seconds)", g_aiTuningGroups[7], &m_minTimeWaitBetweenAttacksSeconds, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max. time to wait between attacks (seconds)", g_aiTuningGroups[7], &m_maxTimeWaitBetweenAttacksSeconds, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max. distance apart to begin attacking when ahead of target (meters)", g_aiTuningGroups[7], &m_maxDistanceApartBeginAttackingAhead, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max. distance apart to begin attacking when behind of target (meters)", g_aiTuningGroups[7], &m_maxDistanceApartBeginAttackingBehind, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min. target speed to consider attacking (mph)", g_aiTuningGroups[7], &m_minTargetSpeedConsiderAttackingMph, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("How much slower than the player to drive while speed matching to attack position", g_aiTuningGroups[7], &m_slowerThanPlayerDriveWhileSpeed, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("How far in front to boost when speed matching the player", g_aiTuningGroups[7], &m_farFrontBoostSpeedMatchingPlayer, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Extra distance in front to boost relative to aggression (meters)", g_aiTuningGroups[7], &m_extraDistanceFrontBoostRelativeAggression, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("How long to wait at the start of the race before doing aggressive driving (seconds)", g_aiTuningGroups[7], &m_aggressionStartDelay, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("How long after hitting something to disable immunity (seconds)", g_aiTuningGroups[7], &m_longAfterHittingSomethingDisableImmunity, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Min time to try and block you for (seconds)", g_aiTuningGroups[8], &m_minTimeTryBlockSeconds, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max time to try and block you for (seconds)", g_aiTuningGroups[8], &m_maxTimeTryBlockSeconds, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max distance ahead to start blocking you (meters)", g_aiTuningGroups[8], &m_maxDistanceAheadBlockingMeters, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Preferred car separation when getting into slam position (meters)", g_aiTuningGroups[8], &m_preferredCarSeparationGettingIntoSlam, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max. time to try and get into slamming position (seconds)", g_aiTuningGroups[8], &m_maxTimeTryGetIntoSlamming, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max. distance between cars, when ahead (meters)", g_aiTuningGroups[8], &m_maxDistanceBetweenCarsAheadMeters, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max. difference in speeds (MPH)", g_aiTuningGroups[8], &m_maxDifferenceSpeedsMPH, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Steer out distance (meters)", g_aiTuningGroups[8], &m_steerOutDistanceMeters, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Steer out time (seconds)", g_aiTuningGroups[8], &m_steerOutTimeSeconds, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Slam time (seconds)", g_aiTuningGroups[8], &m_slamTimeSeconds, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Max. cos angle off lane to stop attack", g_aiTuningGroups[8], &m_maxCosAngleOffLaneStop, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("How soon after starting to slam is the AI car committed and can't stop", g_aiTuningGroups[8], &m_soonAfterStartingSlamAICar, g_aiTuningCfg, 0.0f, 1.0f, 0, 2);
    g_valueDB->m_registry.RegisterFloat("How long a rubbed AI car goes blind for (seconds)", g_aiTuningGroups[9], &m_longRubbedAICarGoesBlind, g_aiTuningCfg, 0.0f, 0.0f, 0, 0);
}

// ==== data ====
// Names for other files of three constants that the game keeps in ai/aiavoidance.cpp (500) and ai/b3aicar.cpp. The linker drops a
// selectany object whose address nobody takes, so these add nothing to the image.
extern __declspec(selectany) const float g_k3A2808 = 500.0f;                   // 0x003A2808
extern __declspec(selectany) const float g_k3A2928 = 100.0f;                   // 0x003A2928
extern __declspec(selectany) const float g_k3A292C = 200.0f;                   // 0x003A292C
// ==== end of data ====
