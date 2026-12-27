// AI tuning: the object at 0x0047A140, filled with defaults and registered with the ValueDB
// (../Export/ValueDB/AI/defaults.cfg, 73 values) by 0x16AFD0 (src/ai/aituning.cpp) at boot.
// Field names come from the registration keys (comments give the group and the key).
#ifndef AI_AITUNING_H
#define AI_AITUNING_H

#include "core/defs.h"
#include "core/random.h"

// The numbers that set how AI drivers behave.
struct CAITuning
{
    float m_outRangeSpeedDecreaseRate;                            // +0x000 AI/Car: "Out of range speed decrease rate"
    float m_maxDesDirAngleChangeOOR;                              // +0x004 AI/Car: "Max desDir angle change OOR"
    float m_angleWantMinSpd;                                      // +0x008 AI/Car: "Angle you want min spd at"
    float m_topSpeedMps;                                          // +0x00C AI/Car: "Top speed mps"
    float m_minSpeedMps;                                          // +0x010 AI/Car: "Min speed mps"
    float m_carAtAffectsSteering;                                 // +0x014 AI/Car: "How much carAt affects steering"
    float m_angleDriftStarted;                                    // +0x018 AI/Car: "Angle at which drift is started"
    float m_maxLock180XDegrees;                                   // +0x01C AI/Car: "Max lock at 180 x degrees"
    float m_driftMaxLock180XDegrees;                              // +0x020 AI/Car: "Drift Max lock at 180 x degrees"
    float m_riskThreshold;                                        // +0x024 AI/Arbitrator: "Risk threshold"
    float m_totalRiskThreshold;                                   // +0x028 AI/Arbitrator: "Total risk threshold"
    float m_currentRiskThreshold;                                 // +0x02C AI/Arbitrator: "Current risk threshold"
    float m_cornerRiskThreshold;                                  // +0x030 AI/Arbitrator: "Corner Risk threshold"
    float m_totalCornerRiskThreshold;                             // +0x034 AI/Arbitrator: "Total corner risk threshold"
    float m_currentCornerRiskThreshold;                           // +0x038 AI/Arbitrator: "Current corner risk threshold"
    float m_avoidLookAheadDistRacecars;                           // +0x03C AI/Avoidance: "AVOID: LookAhead dist racecars"
    float m_avoidSoftNoGoOffsetTime;                              // +0x040 AI/Avoidance: "AVOID: Soft No Go offset time"
    float m_avoidSoftNoGoOffsetDistance;                          // +0x044 AI/Avoidance: "AVOID: Soft No Go offset distance"
    float m_hardNoGoOffsetTime;                                   // +0x048 AI/Avoidance: "Hard No Go offset time"
    float m_hardNoGoOffsetDistance;                               // +0x04C AI/Avoidance: "Hard No Go offset distance"
    float m_distanceDiscardFatallyCollidingRacecar;               // +0x050 AI/Avoidance: "Distance to discard fatally colliding racecar"
    float m_vertDistDiscardTrafficRacecars;                       // +0x054 AI/Avoidance: "Vert dist to discard traffic and racecars"
    float m_dtBetweenEndVehicle;                                  // +0x058 AI/Avoidance: "dt between start and end vehicle"
    float m_speedCarLt10mAway;                                    // +0x05C AI/Avoidance: "Speed when car is <10m away"
    float m_speedCarLt20mAway;                                    // +0x060 AI/Avoidance: "Speed when car is <20m away"
    float m_speedCarLt30mAway;                                    // +0x064 AI/Avoidance: "Speed when car is <30m away"
    float m_speedRiskGt095;                                       // +0x068 AI/Avoidance: "Speed when risk is >0.95"
    float m_speedRiskGt09;                                        // +0x06C AI/Avoidance: "Speed when risk is >0.9"
    float m_avoidSteeringFactor;                         // +0x070 AI/Avoidance: "Steering factor big=>extreme"
    float m_extraSoftNoGoOffsetDistFuture;                        // +0x074 AI/Avoidance: "Extra softNoGo offset dist for future"
    float m_extraSoftNoGoOffsetTimeFuture;                        // +0x078 AI/Avoidance: "Extra softNoGo offset time for future"
    float m_aggressionTimeVariationFactor;                        // +0x07C AI/Avoidance: "Aggression time variation factor"
    float m_aggressionDistVariationFactor;                        // +0x080 AI/Avoidance: "Aggression dist variation factor"
    float m_aggressionTimeVariationOffset;                        // +0x084 AI/Avoidance: "Aggression time variation offset"
    float m_aggressionDistVariationOffset;                        // +0x088 AI/Avoidance: "Aggression dist variation offset"
    float m_distToBrakeSpeedFactor;                          // +0x08C AI/Target: "Dist to brake speed factor big=>fast"
    float m_distUpdateTargetPos;                                  // +0x090 AI/Target: "Dist to update target pos"
    float m_perpDistUpdateTargetPos;                              // +0x094 AI/Target: "Perp dist to update target pos"
    float m_driftSpeedThreshold;                                  // +0x098 AI/Target: "Drift speed threshold"
    float m_cornerRadiusGiveMaxOffsetPos;                         // +0x09C AI/Target: "Corner radius to give max offset pos"
    float m_timeUntilHitApexDriftingSeconds;                      // +0x0A0 AI/Target: "Time until we hit the apex at which to start drifting (seconds)"
    int   m_cornerStartSegments;                        // +0x0A4 AI/Target: "Number of segments to extend the start of any corner"
    int   m_cornerStartSegmentsDrifting;                // +0x0A8 AI/Target: "Number of segments to extend the start of any corner (when drifting)"
    int   m_cornerExtraSegments;                   // +0x0AC AI/Target: "Max. number of extra segments to extend the corner based on your speed"
    int   m_cornerExtraSegmentsDrifting;                  // +0x0B0 AI/Target: "Max. number of extra segments to extend the corner based on your speed (when drifting)"
    float m_farAwayFromTrueApexMove;                              // +0x0B4 AI/Target: "How far away from the true apex to move the apex point of a corner when drifting (meters)"
    float m_closeTargetCarProperSpeedMatching;                    // +0x0B8 AI/Driver: "How close the target car must be to start proper speed matching (meters)"
    float m_maximumDistanceFromPlayerStickySpeed;                 // +0x0BC AI/Driver: "Maximum distance from player to start doing sticky speed matching (metres)"
    float m_maximumDiffenceSpeedsStickySpeedMatching;             // +0x0C0 AI/Driver: "Maximum diffence in speeds for sticky speed matching (MPH)"
    float m_minAggressionAttacking;                               // +0x0C4 AI/Aggressive Driving: "Min. aggression before we start attacking"
    float m_minTimeWaitBetweenAttacksSeconds;                     // +0x0C8 AI/Aggressive Driving: "Min. time to wait between attacks (seconds)"
    float m_maxTimeWaitBetweenAttacksSeconds;                     // +0x0CC AI/Aggressive Driving: "Max. time to wait between attacks (seconds)"
    float m_maxDistanceApartBeginAttackingAhead;                  // +0x0D0 AI/Aggressive Driving: "Max. distance apart to begin attacking when ahead of target (meters)"
    float m_maxDistanceApartBeginAttackingBehind;                 // +0x0D4 AI/Aggressive Driving: "Max. distance apart to begin attacking when behind of target (meters)"
    float m_minTargetSpeedConsiderAttackingMph;                   // +0x0D8 AI/Aggressive Driving: "Min. target speed to consider attacking (mph)"
    float m_slowerThanPlayerDriveWhileSpeed;                      // +0x0DC AI/Aggressive Driving: "How much slower than the player to drive while speed matching to attack position"
    float m_farFrontBoostSpeedMatchingPlayer;                     // +0x0E0 AI/Aggressive Driving: "How far in front to boost when speed matching the player"
    float m_extraDistanceFrontBoostRelativeAggression;            // +0x0E4 AI/Aggressive Driving: "Extra distance in front to boost relative to aggression (meters)"
    float m_aggressionStartDelay;                 // +0x0E8 AI/Aggressive Driving: "How long to wait at the start of the race before doing aggressive driving (seconds)"
    float m_longAfterHittingSomethingDisableImmunity;             // +0x0EC AI/Aggressive Driving: "How long after hitting something to disable immunity (seconds)"
    float m_minTimeTryBlockSeconds;                               // +0x0F0 AI/Aggressive Driving/Slam: "Min time to try and block you for (seconds)"
    float m_maxTimeTryBlockSeconds;                               // +0x0F4 AI/Aggressive Driving/Slam: "Max time to try and block you for (seconds)"
    float m_maxDistanceAheadBlockingMeters;                       // +0x0F8 AI/Aggressive Driving/Slam: "Max distance ahead to start blocking you (meters)"
    float m_preferredCarSeparationGettingIntoSlam;                // +0x0FC AI/Aggressive Driving/Slam: "Preferred car separation when getting into slam position (meters)"
    float m_maxTimeTryGetIntoSlamming;                            // +0x100 AI/Aggressive Driving/Slam: "Max. time to try and get into slamming position (seconds)"
    float m_maxDistanceBetweenCarsAheadMeters;                    // +0x104 AI/Aggressive Driving/Slam: "Max. distance between cars, when ahead (meters)"
    float m_maxDifferenceSpeedsMPH;                               // +0x108 AI/Aggressive Driving/Slam: "Max. difference in speeds (MPH)"
    float m_steerOutDistanceMeters;                               // +0x10C AI/Aggressive Driving/Slam: "Steer out distance (meters)"
    float m_steerOutTimeSeconds;                                  // +0x110 AI/Aggressive Driving/Slam: "Steer out time (seconds)"
    float m_slamTimeSeconds;                                      // +0x114 AI/Aggressive Driving/Slam: "Slam time (seconds)"
    float m_maxCosAngleOffLaneStop;                               // +0x118 AI/Aggressive Driving/Slam: "Max. cos angle off lane to stop attack"
    float m_soonAfterStartingSlamAICar;                           // +0x11C AI/Aggressive Driving/Slam: "How soon after starting to slam is the AI car committed and can't stop"
    float m_longRubbedAICarGoesBlind;                             // +0x120 AI/Aggressive Driving/Reactions: "How long a rubbed AI car goes blind for (seconds)"
    float m_rest[3];                    // +0x124 not registered; the object ends at +0x130 at the latest, where g_trailMemory begins

    void Init();                        // 0x16AFD0 (this=EAX)
};

extern CAITuning g_aiTuning;            // 0x0047A140
extern CRandom   g_aiRandom;            // 0x0047A138 the AI's random generator (seeded by
                                        // CAIBehaviour::Reset, 0x169490 and ai/aiarbitrator; was g_aiEventId)

#endif
