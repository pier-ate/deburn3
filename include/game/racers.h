// The race in progress (CRaceState, 0x0073A184): its racers (CRacer, 0x27E0 bytes each), how far each has got
// (CRaceProgress) and the points along the track that measure it (CSplit).
#ifndef GAME_RACERS_H
#define GAME_RACERS_H

#include "core/defs.h"
#include "core/inobject.h"
#include "score/boostbar.h"           // CBoostBar (embedded at +0xCC)
#include "score/scorestate.h"         // CB3FinishedScore, CScoreCombo, CThresholdTracker (embedded)

struct CScoreGateRef;
struct CMoveSegment;
struct CAIPlanner;
struct CAIBehaviour;
struct CRoadSeg;
struct SCarDamage;
struct SCarDefinition;
struct CMatrix;                       // only declared: with core/matrix.h included here 0x5C380 and 0x5F4A0 change
struct CVec4;
struct CStartPlace;                   // world/eventmarkers.h
struct SFxObj;                        // fx/fxtypes.h
struct CB3AIDriver;                   // ai/b3aidriver.h
class CVehicleSound;                  // audio/vehicleaudiomgr.h

// The part of a racer's AI driver read here.
struct CRacerAI
{
    char  pad[0x4D8C];
    bool  disabled;                     // 0x4D8C
};

// CRaceProgress::state (ScoreUpdate, score/score.cpp). A race begins in one of the first two: the offline modes have the rolling start
// (CB3StageLogic::HasRollingStart), all others the standing one, with the digits of a countdown.
enum ERaceState
{
    RACESTATE_ROLLING_START  = 0,       // before a rolling start: the car goes at 50 mph, the computer drives the players' too
    RACESTATE_STANDING_START = 1,       // before a standing start: the car waits on the grid, a boost start is possible
    RACESTATE_RACING         = 2,
    RACESTATE_FINISHED       = 3,       // the race is over for this racer
};

// CRaceProgress::kind.
enum ERacerKind
{
    RACERKIND_PLAYER  = 0,              // a local player
    RACERKIND_AI      = 1,
    RACERKIND_NETWORK = 2,              // a player on another console
    RACERKIND_GHOST   = 3               // "Ghost car" (world/b3world.cpp); no racer has it
};

// CRaceProgress::attackMode: how fiercely the AI drivers behave (CB3StageLogic::GetAIMode).
enum EAIMode
{
    AIMODE_NORMAL    = 0,
    AIMODE_ROAD_RAGE = 1
};

// CRaceProgress::driveStage.
enum EDriveStage
{
    DRIVESTAGE_GRID    = 0,             // waits for the start; the engine may be revved
    DRIVESTAGE_RACING  = 1,
    DRIVESTAGE_STOPPED = 2              // the race is over for it, or its connection is lost
};

enum { ESCAPEKIND_RACER = 12 };         // CRaceProgress::crashEscapeKind for a racer's wreck, else it is a TRAFFICTYPE_

// Per-racer race state, embedded at CRacer+0x10D0 and running to the end of the racer: the running score (the base), what the
// score code remembers of the other racers and of the race so far, and from +0x6C8 on the driver's part.
// CRaceProgress::LapDistance (0x194380) takes this sub-object in ECX.
// The arrays of six have one entry per racer slot. Nothing in here may need more than 4-byte alignment.
struct CRaceProgress : public CB3FinishedScore
{
    CRacer   *racer;                    // 0x0C8 (racer+0x1198) the racer this belongs to
    CBoostBar boostBar;                 // 0x0CC (racer+0x119C)
    CScoreCombo combo;                  // 0x124 (racer+0x11F4)
    struct SFxObj *crashRecorder;       // 0x278 (racer+0x1348) the recorder of the crash (fx/fxtypes.h), or 0
    int       state;                    // 0x27C (racer+0x134C) ERaceState
    float     startTime;                // 0x280 (racer+0x1350) world time of the start, < 0 not set
    float     timeLeft;                 // 0x284 (racer+0x1354) of timeLimit, set only by the online road rage; else -1
    float     cleanDistance;            // 0x288 metres moved while not crashing
    float     lapStart;                 // 0x28C distance at the start of the first lap (later laps leave it), -1 before
    const CScoreGateRef *startGate;     // 0x290 the gate that begins the first lap, or 0
    const CScoreGateRef *lapGate;       // 0x294 the gate that ends a lap
    int       m298;                     // 0x298
    int       m29C;                     // 0x29C
    float     moveFrom[4];              // 0x2A0 position in the last frame and in this one: a CMoveSegment (Movement())
    float     moveTo[4];                // 0x2B0
    bool      facingBackwards;          // 0x2C0
    bool      lapTimesFull;             // 0x2C1 eight laps are over: lapTimes is written from the start again
    char      pad2C2[2];
    int       numLaps;                  // 0x2C4
    float     lapTime;                  // 0x2C8
    float     lapStartTime;             // 0x2CC
    float     timeLimit;               // 0x2D0 (racer+0x13A0) the time limit, < 0 for none
    bool      perfectLap;               // 0x2D4 no crash so far in this lap,
    bool      lastLapPerfect;           // 0x2D5 and in the last one
    bool      burnoutLap;               // 0x2D6 boosting since the start of this lap,
    bool      lastLapBurnout;           // 0x2D7 and all through the last one
    float     lapLeadTime;              // 0x2D8 time of the last award for leading at the end of a lap
    int       numGatesPassed;           // 0x2DC gates of this lap
    int       numGates;                 // 0x2E0 gates before the lap gate
    const CScoreGateRef *gates;         // 0x2E4
    int       gateTimes[8];             // 0x2E8 race times (floats)
    CAwardTracker lastHit;              // 0x308 (racer+0x13D8) what caused the last crash (its CRaceResult)
    int       crashesPerLap[8];         // 0x318
    int       lapCrashes;               // 0x338 crashes in this lap
    float     crashTime;                // 0x33C time of the last crash
    float     resetTime;                // 0x340 (racer+0x1410) time of the last reset after a crash
    int       previousSplit;            // 0x344
    float     splitFrac;                // 0x348 fraction through the current split
    int       split;                    // 0x34C current split index
    int       lapIndex;                 // 0x350 laps counted by the splits, -1 before the start line: RaceLength(lapIndex + 1) is the length of the laps done
    int       numJumps;                 // 0x354
    CThresholdTracker air;              // 0x358 metres in the air,
    CThresholdTracker oncoming;         // 0x374 in the oncoming lanes,
    CThresholdTracker drift;            // 0x390 drifting
    CThresholdTracker fastBoost;        // 0x3AC seconds of boosting faster than 120 mph
    bool      airPaid;                  // 0x3C8 the present jump, oncoming or drift is long enough to pay
    bool      oncomingPaid;             // 0x3C9
    bool      driftPaid;                // 0x3CA
    bool      crashBreakerUsed;         // 0x3CB
    int       numNearMisses;            // 0x3CC
    int       nearMissChain;            // 0x3D0 near misses in a row
    int       m3D4;                     // 0x3D4 set to 0, no reader known
    float     m3D8;                     // 0x3D8 the same
    float     nearMissUpdateTime;       // 0x3DC time of the last DetectAndScoreNearMiss
    float     nearMissTime;             // 0x3E0 time of the last near miss
    float     nearMissChainEndTime;     // 0x3E4
    unsigned char nearCars[8];          // 0x3E8 the traffic cars near now, 0xFF for none
    float     nearCarTimes[8];          // 0x3F0 when each was near last
    bool      nearCarArmed[8];          // 0x410 it counts when left behind (cleared by a touch)
    CThresholdTracker nearMiss;         // 0x418 the chain's length
    int       numCrashEscapes;          // 0x434
    bool      nearWreck[6];             // 0x438 a wreck is near,
    char      pad43E[2];
    float     wreckLeftTime[6];         // 0x440 when we left it, -1 for none
    float     crashEscapeTime[6];       // 0x458 last crash escape
    int       crashEscapeKind[6];       // 0x470 ESCAPEKIND_RACER for a racer's wreck, else the TRAFFICTYPE_ of the traffic car (its m_type)
    float     crashEscapeHeight[6];     // 0x488 how high it was over us, -1 for not
    float     crashEscapeDistance[6];   // 0x4A0 the least distance, -1 for none
    float     slamBoost;                // 0x4B8 (racer+0x1588) total of g_slamBoost for slams given
    float     slamTime;                 // 0x4BC (racer+0x158C) last slam given
    struct SSlamTally                   // slams taken from other racers
    {
        int   count;                    // +0x00
        float total;                    // +0x04 of g_slamBoost
        float when;                     // +0x08 the last one (racer+0x1598), -1 for none
        bool  lastWasShunt;                     // +0x0C (racer+0x159C) the last slam, given or taken, was a shunt, not from the side (UpdateWobble)
        char  pad0D[3];
    };
    union
    {
        SSlamTally slamsTaken;          // 0x4C0
        struct
        {
            char   pad4C0[8];
            float  slammedTime;         // 0x4C8 slamsTaken.when, for pointers to members of the racer
        };
    };
    int       slamKind;                 // 0x4D0 (racer+0x15A0) CarsMeeting's answer for the last slam given or taken
    CRacer   *lastTakedown;             // 0x4D4 the last racer taken down, while it crashes
    float     takedownTimes[6];         // 0x4D8 (racer+0x15A8) when we made that racer crash, -1 for not (paid out a little later)
    bool      takedownAftertouch[6];    // 0x4F0 (racer+0x15C0) by aftertouch
    bool      takedownPsycheOut[6];     // 0x4F6 (racer+0x15C6) by tailgating
    unsigned char m4FC;                 // 0x4FC (racer+0x15CC) bit 15 of the wall's surface when its car crashed into one: 1 = a takedown here can be a signature one
    char      pad4FD[3];
    float     takedownTime;             // 0x500 last takedown paid, -1 for none
    bool      m504;                     // 0x504 (racer+0x15D4) cleared, no reader known, like the next
    bool      m505;                     // 0x505
    bool      takenDown;                // 0x506 (racer+0x15D6) this crash is a rival's takedown,
    bool      wasTakenDown;             // 0x507 (racer+0x15D7) the same, but kept by a reset
    CRacer   *takedownCredit;           // 0x508 (racer+0x15D8) the last racer whose crash was credited to us as the last to touch it
    CRacer   *takenDownBy;              // 0x50C (racer+0x15DC)
    float     touchTimes[6];            // 0x510 last contact with each racer
    float     contactTimers[6];         // 0x528 seconds of contact,
    float     contactStart[6];          // 0x540 and when it began
    bool      touchedBefore[6];         // 0x558 the cars touched in the last frame,
    bool      touching[6];              // 0x55E and in this one
    CThresholdTracker rubbing;          // 0x564 seconds
    int       rubbingSlot;              // 0x580 (racer+0x1650) the racer rubbed, -1 for none
    float     rubbedTime;               // 0x584 (racer+0x1654) an AI car's: last time it was rubbed
    int       propHits;                 // 0x588
    float     propHitTime;              // 0x58C
    int       propChain;                // 0x590 props hit in a row
    int       bestPropChain;            // 0x594
    CThresholdTracker tailgating;       // 0x598 seconds
    int       tailgateSlot;             // 0x5B4 (racer+0x1684) the racer tailgated, -1 for none
    bool      tailgated;                // 0x5B8 (racer+0x1688) another racer tailgates this one
    bool      revengeDue[6];            // 0x5B9 (racer+0x1689) that racer took us down and still has it coming
    bool      revengeTaken;             // 0x5BF (racer+0x168F) this crash is another racer's revenge
    float     tradePaintTime;           // 0x5C0 (racer+0x1690)
    CThresholdTracker grinding;         // 0x5C4 seconds
    CRacer   *grindRacer;               // 0x5E0 (racer+0x16B0) the racer ground
    bool      isGrinding;               // 0x5E4 (racer+0x16B4) set by each contact, cleared once a frame
    bool      takedownDenied;           // 0x5E5 the awards ScoreWindowAwards has to pay
    bool      youWereLucky;             // 0x5E6
    bool      m5E7;                     // 0x5E7 cleared, no reader known
    float     nonFatalHitTime;          // 0x5E8
    CRacer   *contactRacer;             // 0x5EC (racer+0x16BC) the other racer of the last hit (a slam or trading paint, given or taken; grinding: taken only),
    float     contactTime;              // 0x5F0 (racer+0x16C0) and when, -1 for never
    float     carHealth;                    // 0x5F4 (racer+0x16C4) the state of the car, 1 whole, 0 wrecked (not its boost)
    int       livesLeft;                // 0x5F8 (racer+0x16C8) cars left to wreck, -1 where they are not counted
    float     distanceOffset;           // 0x5FC
    CRacerEndBlock finalScore;          // 0x600 (racer+0x16D0) the score as it was when the race ended
    CStartPlace **startPlace;           // 0x6C8 (racer+0x1798) where its car starts: an entry of g_eventMarkers.m_startPlaces
    int       driveStage;               // 0x6CC (racer+0x179C) EDriveStage
    char      pad6D0[0x7D0 - 0x6D0];
    int       gateSet;                  // 0x7D0 (racer+0x18A0) which of the two start and lap gates are its own, < 0 none
    float     gaps[6];                  // 0x7D4 (racer+0x18A4) how far each racer is ahead of this one (UpdateRacerGaps)
    float     m7EC;                     // 0x7EC (racer+0x18BC) set to 0, no reader known, like the next
    float     m7F0;                     // 0x7F0
    CRoadSeg *roadSegment;              // 0x7F4 (racer+0x18C4) the road under the car,
    unsigned short roadNode;            // 0x7F8 (racer+0x18C8) and the node in it
    unsigned char roadLane;             // 0x7FA (racer+0x18CA) which lane of the road (UpdateCurrentAILaneSegment), 0xFF for none
    char      pad7FB;
    float     sliceFrac;                // 0x7FC (racer+0x18CC) how far through the slice
    int       slice;                    // 0x800 (racer+0x18D0) the split of the road under the car, < 0 off the road
    char      pad804[0x810 - 0x804];
    float     roadDirection[4];         // 0x810 (racer+0x18E0) (RoadDirection())
    int       retiredSlice;             // 0x820 (racer+0x18F0) `slice` when the race ended for the racer
    int       retiredSection;           // 0x824 (racer+0x18F4) its car's m_streamSection then
    bool      visible;                  // 0x828 (racer+0x18F8) the car is drawn
    bool      m829;                     // 0x829 (racer+0x18F9) set, no reader known
    bool      crashing;                 // 0x82A (racer+0x18FA)
    bool      stoppedCrashing;          // 0x82B (racer+0x18FB) its car has just been put on the road (set-up, or the end of a crash): for one frame
    bool      inOncoming;               // 0x82C (racer+0x18FC) in the oncoming lanes
    bool      hornOn;                   // 0x82D (racer+0x18FD) it sounds the horn; traffic in front of it moves over
    bool      keepBlur;                 // 0x82E (racer+0x18FE) draw the car with the blur flag set (DrawModel)
    unsigned char lightFlags;           // 0x82F (racer+0x18FF) lights of the car model
    unsigned char sidedIndicators;      // 0x830 (racer+0x1900) the indicators of the front and the rear glow in two colours
    bool      strongFlame;              // 0x831 (racer+0x1901) handed to CBoostBar::GetFlame for the boost flames' glow
    char      pad832[2];
    int       framesOffRoad;            // 0x834 (racer+0x1904) frames in which no road was found
    int       positionSample;              // 0x838 (racer+0x1908) the next of positionSamples to write
    float     positionSpread;              // 0x83C (racer+0x190C) the greatest of them minus the least (UpdateSpeedSpread)
    float     positionSamples[4];       // 0x840 (racer+0x1910) the length of the car's position in the last frames
    int       kind;                     // 0x850 (racer+0x1920) ERacerKind
    CVehicleSound *voice;               // 0x854 (racer+0x1924) the sounds of its car, 0 for none: a CVehicleAudio or CVehicleAudioAI
    char      pad858[0x860 - 0x858];
    float     replayMatrix[16];         // 0x860 (racer+0x1930) where the car is drawn while a slam shakes it (UpdateWobble; no replay)
    int       carIdLow;                    // 0x8A0 (racer+0x1970) the car's id, a CgsID (CarId())
    int       carIdHigh;                    // 0x8A4 (racer+0x1974)
    int       loadStep;                 // 0x8A8 (racer+0x1978) CB3RaceCar::Prepare's: 1, 0x18 = start, 2, 3 = wait for the file, 0x17
    int       m8AC;                     // 0x8AC (racer+0x197C) set to 0, no reader known
    int       carCategory;              // 0x8B0 (racer+0x1980) the car's category (m_carCategory in vehicle/vehiclemodel.h)
    unsigned short name[16];            // 0x8B4 (racer+0x1984) the player's name
    int       loadId;                   // 0x8D4 (racer+0x19A4) the request to load the car's model (g_loadQueue), 0 = done
    bool      active;                   // 0x8D8 (racer+0x19A8) takes part: its car is stepped
    bool      m8D9;                     // 0x8D9 (racer+0x19A9) cleared, no reader known
    bool      loaded;                   // 0x8DA (racer+0x19AA) the load queue sets it when the model is in memory
    bool      atReplayPlace;            // 0x8DB (racer+0x19AB) drawn at replayMatrix, not at the car's place
    float     m8DC;                     // 0x8DC (racer+0x19AC) -1, no reader known; the next three are set to 0, 0 and 1.2
    float     m8E0, m8E4, m8E8;         // 0x8E0
    char      slot;                     // 0x8EC (racer+0x19BC) index into g_racerSlots (signed)
    char      controlsOn;               // 0x8ED (racer+0x19BD) the player's pad drives the car; cleared when a player opens the pause page online
    bool      mayStopCrashing;          // 0x8EE (racer+0x19BE) the crash of its car may end (CVehicle::StopCrashing); set at the set-up, nothing clears it
    char      pad8EF;
    float     driveDir[4];              // 0x8F0 (racer+0x19C0) AI drivers: the way the car goes while it moves without physics,
    float     lastDriveDir[4];          // 0x900 (racer+0x19D0) and in the last frame
    float     checkpointTimes[8];       // 0x910 (racer+0x19E0) AI drivers: seconds from the checkpoint before to this one
    char      planner[0x9C8 - 0x930];   // 0x930 (racer+0x1A00) the start of the AI's planner (Planner())
    CRacerAI *netPlayer;                       // 0x9C8 (racer+0x1A98)
    char      pad9CC[0xAA0 - 0x9CC];
    char      behaviour[0xAFC - 0xAA0]; // 0xAA0 (racer+0x1B70) the planner's behaviour (Behaviour())
    char      padAFC[0x1310 - 0xAFC];
    float     aggression;               // 0x1310 (racer+0x23E0)
    char      pad1314[0x1320 - 0x1314];
    float     aggressionGain;                // 0x1320 (racer+0x23F0) aggression that a slam adds
    float     maxAggression;            // 0x1324 (racer+0x23F4)
    char      pad1328[0x133C - 0x1328];
    float     catchupAllowedTime;                    // 0x133C (racer+0x240C) an AI car's: race time five seconds after it was taken down
    char      pad1340[0x1347 - 0x1340];
    bool      wantsBoost;                    // 0x1347 (racer+0x2417) set while a takedown is shown and the computer drives, if the player was boosting (STakedownShow::Update)
    char      pad1348[0x1370 - 0x1348];
    CCarEntity *car;                    // 0x1370 (racer+0x2440) the car (local players and AI drivers)
    float     carWidth;                 // 0x1374 (racer+0x2444) of the car's box, metres
    float     carLength;                // 0x1378 (racer+0x2448)
    float     roadHeight;               // 0x137C (racer+0x244C) how high the car is over the road
    int       attackMode;               // 0x1380 (racer+0x2450) EAIMode
    float     lastCheckpointTime;       // 0x1384 (racer+0x2454) race time at the last checkpoint
    unsigned short lastSlice;           // 0x1388 (racer+0x2458) `slice` in the last frame, 0xFFFF for none
    unsigned short lastGoodSlice;       // 0x138A (racer+0x245A) the last one where the car was not under the road
    signed char nextCheckpoint;         // 0x138C (racer+0x245C) AI drivers: index into the speed profile's entries
    bool      crashProtected;                    // 0x138D (racer+0x245D) set while a takedown is shown to this player (STakedownShow)
    bool      skipNextUpdate;           // 0x138E (racer+0x245E) AI drivers: no steering in the next frame
    char      pad138F;
    int       framesBelowRoad;          // 0x1390 (racer+0x2460) frames under the road; after 60 the car is put back
    int       loadState;                // 0x1394 (racer+0x2464) CB3AICar::Prepare's: 1, 0x18 = start, 0x17 = done
    char      pad1398[0x13A0 - 0x1398];
    struct CPad **pads;                 // 0x13A0 (racer+0x2470) local players: the player's entry at g_game+0x28930, which begins with its pad
    unsigned char packedControls[3];    // 0x13A4 (racer+0x2474) for the network: throttle and brake, steering, buttons and gear
    char      pad13A7[0x13B0 - 0x13A7];
    char      crashRecorderMemory[0x34C];   // 0x13B0 (racer+0x2480) local players: the recorder of the crash (CrashRecorder())
    char      pad16FC[4];
    int       playerIndex;              // 0x1700 (racer+0x27D0) local player index (indexes
                                        //        g_playerFlows; the game modes test it == 0)
    float     stuckTime;                // 0x1704 (racer+0x27D4) until a car that the AI drives and that stands still is put back, -1 = no
    bool      aiControlled;                      // 0x1708 (racer+0x27D8) the AI drives the car (rumble stops)
    bool      watching;                 // 0x1709 (racer+0x27D9)
    char      pad170A[0x1710 - 0x170A];

    float LapDistance();                // 0x00194380 (this=ECX, ret XMM0)
    float LapFraction();                // 0x00194430 (this=ECX, ret XMM0) the share of the race driven: LapProgress / the length of numLaps laps, 0 before the start line
    // score.cpp. The racer is reached through the back pointer at +0xC8.
    void LinkRacer(struct CRacer *other);       // 0x00197720 (this=ECX, other=EAX)
    bool CheckIfNeedRevenge(CRaceProgress *other);       // 0x001941C0 (this=ECX, other=EAX)
    bool TookSlamWithin(float margin);          // 0x00198190 (this=EAX, ret 4)
    bool TradedPaintWithin(float margin);          // 0x001981D0 (this=EAX, ret 4)
    bool ResetWithin(float margin);          // 0x00198210 (this=EAX, ret 4)
    void SetFinished(int reason);               // 0x001986A0 (this=ESI, reason on the stack, ret 4; ends the racer's race)

    // Distance covered within the current lap, interpolated between splits.
    inline float SplitDistance();
    // LapProgress as a plain function (score.cpp, 0x00194400), which only FlowEntryScore 0x164200 calls.
    // Must stay a second definition; all others use the inline LapProgress.
    float GetLapProgress();
    // 0x00194200 (this=EDX, b=ECX): whether this is ahead of b. Same function as the
    // __fastcall RaceProgressAhead(b, a) in vehicle/raceposition.h.
    bool IsAheadOf(const CRaceProgress *b) const;
    // 0x001942F0 (score.cpp): whether this racer is ahead of y by split, split fraction, then slot.
    // Must be a member, not a free function.
    bool RacerAhead(CRaceProgress *y);
    // Distance covered since lapStart, or 0 if there is no lap start.
    // Must be __forceinline.
    __forceinline float LapProgress()
    {
        if (lapStart == -1.0f)
            return 0.0f;
        return LapDistance() - lapStart;
    }

    // The parts that cannot be members of their own type here: they need a higher alignment than the racer has.
    __forceinline CMoveSegment &Movement() { return *(CMoveSegment *)moveFrom; }
    __forceinline CVec4 &MoveFrom() { return *(CVec4 *)moveFrom; }
    __forceinline CVec4 &MoveTo() { return *(CVec4 *)moveTo; }
    __forceinline CVec4 &RoadDirection() { return *(CVec4 *)roadDirection; }
    __forceinline const CVec4 &RoadDirection() const { return *(const CVec4 *)roadDirection; }
    __forceinline CVec4 &DriveDir() { return *(CVec4 *)driveDir; }
    __forceinline CVec4 &LastDriveDir() { return *(CVec4 *)lastDriveDir; }
    __forceinline const CMatrix &ReplayMatrix() const { return *(const CMatrix *)replayMatrix; }
    __forceinline CMatrix &ReplayMatrix() { return *(CMatrix *)replayMatrix; }
    __forceinline CAIPlanner &Planner() { return *(CAIPlanner *)planner; }
    __forceinline CB3AIDriver &Driver() { return *(CB3AIDriver *)planner; }     // derived from the planner, in effect: the same address
    __forceinline SFxObj &CrashRecorder() { return *(SFxObj *)crashRecorderMemory; }
    __forceinline CAIBehaviour &Behaviour() { return *(CAIBehaviour *)behaviour; }
    __forceinline const CgsID &CarId() const { return *(const CgsID *)&carIdLow; }
};
// The virtual functions of the same object (vehicle/modelbase.h).
class CB3RaceCar;
inline CRacer *RacerOf(CB3RaceCar *car) { return (CRacer *)car; }
typedef char CheckSize_CRaceProgress[sizeof(CRaceProgress) == 0x1710 ? 1 : -1];

// CRaceProgress under its name in the original.
struct CB3Score : public CRaceProgress
{
    bool Prepare(int slot);                     // 0x00192EA0 (score.cpp; slot=EAX, this=EDI)
};

// One racer: a player, a computer driver or a player on another console, with the model of the car and all scores. `car` is the
// body that moves and breaks (CCarEntity). CB3RaceCar (vehicle/modelbase.h) is the same object with its virtual functions.
struct CRacer                           // 0x27E0 bytes
{
    char          pad0000[0x10];
    float         matrix[16];           // 0x0010 the car's place (Matrix(), Left() .. Position())
    char         *model;                // 0x0050 the car's loaded model (its box is at +0xE80)
    char          pad0054[0x64 - 0x54];
    float         speed;                // 0x0064 metres per second
    char          pad0068;
    char          colour;               // 0x0069 the car's colour, also in a recording's header (CSnapHeader::colours)
    char          pad006A[0x90 - 0x6A];
    char          damage[0x490];        // 0x0090 the start of the car's SCarDamage (Damage()), which reaches to 0x10C0
    float         ground[4];            // 0x0520 the road under the car: its normal and the height over it (Ground())
    char          pad0530[0x10C0 - 0x530];
    bool          airborne;             // 0x10C0
    char          pad10C1;
    bool          drifting;             // 0x10C2
    char          pad10C3[0x10D0 - 0x10C3];
    CRaceProgress progress;             // 0x10D0

    void Retire(int reason);            // 0x0018E050 (this=EAX, ret 4); track/championshipchallenge.cpp calls it
    bool HasFullPhysics();              // 0x00171880 (ai/aigaps; this=EAX, ret AL): it has a car, simulated in full

    __forceinline SCarDefinition &Definition() { return *(SCarDefinition *)matrix; }        // +0x10 (physics/cardamage.h): place, model, lights
    __forceinline CMatrix &Matrix() { return *(CMatrix *)matrix; }        // not a CMatrix: that would move the racers in CRaceState
    __forceinline CVec4 &Left() { return *(CVec4 *)&matrix[0]; }           // +0x10 to the car's left
    __forceinline CVec4 &At() { return *(CVec4 *)&matrix[8]; }             // +0x30
    __forceinline const CVec4 &Left() const { return *(const CVec4 *)&matrix[0]; }
    __forceinline const CVec4 &At() const { return *(const CVec4 *)&matrix[8]; }
    __forceinline const CVec4 &Position() const { return *(const CVec4 *)&matrix[12]; }    // +0x40
    __forceinline CVec4 &Ground() { return *(CVec4 *)ground; }              // +0x520
    __forceinline SCarDamage &Damage() { return *(SCarDamage *)damage; }    // +0x90 (physics/cardamage.h)
    __forceinline const SCarDamage &Damage() const { return *(const SCarDamage *)damage; }
};
typedef char CheckSize_CRacer[sizeof(CRacer) == 0x27E0 ? 1 : -1];

// One measuring point of a lap: its distance from the start line.
struct CSplit
{
    float distance;
    float pad;
};

enum { kMaxRacers = 6 };

// One AI driver as raw storage (the class is ai/b3aicar.h's CB3AICar, 0x2470 bytes).
// The five live inside the race state (0x73F190 = 0x73A184 + 0x500C; the entity manager reaches
// them as 0x60EA00 + 0x130790, counted by numAIDrivers). Must be members of the same object as the counts (0x25850).
struct CAIDriverSlot
{
    char pad0000[0x23F8];
    int  difficultyType;                // +0x23F8 CB3AIDriver::m_difficultyType, 0..2
    char pad23FC[0x2470 - 0x23FC];

    // The part that a driver shares with a racer (everything before the end of this object).
    CRacer *Racer() { return (CRacer *)this; }
};

// One racer driven over the network, as raw storage. They lie at 0x74A7C0, behind the AI drivers, counted by numNet.
struct CNetRacerSlot
{
    char        pad0000[0x19BC];
    signed char m_player;               // +0x19BC its place in the net session
    char        pad19BD[0x1AB0 - 0x19BD];

    CRacer *Racer() { return (CRacer *)this; }      // the part that it shares with a racer
};

// The race in progress, at 0x0073A184: the track's splits and the racers.
struct CRaceState
{
    CSplit  *splits;                    // 0x00 (0x73A184)
    int      numSplits;                 // 0x04 (0x73A188)
    int      numFinished;               // 0x08 (0x73A18C) racers that came to the end of the race; the next one's rank
    int      trackIdLo;                       // 0x0C (0x73A190) the loaded track, a CgsID, 0 for none (SetWorldTrackID 0x1AAE30)
    int      trackIdHi;                       // 0x10 (0x73A194)
    bool     pointToPoint;              // 0x14 (0x73A198) the course has an end and no laps (LapDistance); from the list of tracks (SetWorldTrackID)
    bool     trackNameHasM;             // 0x15 (0x73A199) the fourth letter of the track's name is an M
    bool     roadDirection;             // 0x16 (0x73A19A) a car is put back on the road from its right edge (else from the left): the cars drive on the right there (CIdList::flags2)
    char     pad17;
    int      numRacers;                 // 0x18 (0x73A19C)
    int      numPrepared;               // 0x1C (0x73A1A0) while loading: racers whose car is loaded
    int      numActiveRacers;            // 0x20 (0x73A1A4) really all racers still in the race (0x24F10)
    CRacer  *racers[kMaxRacers];        // 0x24 (0x73A1A8)
    int      numLocal;                  // 0x3C (0x73A1C0) players on this console, in racerPool
    int      numAIDrivers;                 // 0x40 (0x73A1C4) computer drivers, in aiDrivers (not network players)
    int      numNet;                    // 0x44 (0x73A1C8) racers driven over the network (CNetRacerSlot)
    char     pad48[0x4C - 0x48];
    CRacer   racerPool[2];              // 0x4C (0x73A1D0) indexed by local player
    CAIDriverSlot aiDrivers[5];         // 0x500C (0x73F190) the AI drivers (also frontend g_feShowCars)
};
#define g_raceState IN_OBJECT(g_world, 0x12b784, CRaceState *)  // 0x0073A184

inline float CRaceProgress::SplitDistance()
{
    if (g_raceState.numSplits == 0)
        return 0.0f;
    float start = 0.0f;
    if (split)
        start = g_raceState.splits[split - 1].distance;
    return splitFrac * (g_raceState.splits[split].distance - start) + start;
}

// Total race distance for numLaps laps.
inline float RaceLength(int numLaps)
{
    return (float)numLaps * g_raceState.splits[g_raceState.numSplits - 1].distance;
}

// The racer of a local player, or 0 (the rumble code, 0x17C50).
inline CRacer *GetRacer(int i)
{
    if (i < g_raceState.numLocal)
        return &g_raceState.racerPool[i];
    return 0;
}

#endif
