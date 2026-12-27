// The race in progress (CRaceState, 0x0073A184): its racers (CRacer, 0x27E0 bytes each), how far each has got
// (CRaceProgress) and the points along the track that measure it (CSplit).
#ifndef GAME_RACERS_H
#define GAME_RACERS_H

#include "core/inobject.h"
#include "score/boostbar.h"           // CBoostBar (embedded at +0xCC)

struct CMatrix;                         // only declared: with core/matrix.h included here 0x5C380 and 0x5F4A0 change
struct CVec4;

// The part of a racer's AI driver read here.
struct CRacerAI
{
    char  pad[0x4D8C];
    bool  disabled;                     // 0x4D8C
};

// Per-racer race state, embedded at CRacer+0x10D0 and running to the end of the racer.
// CRaceProgress::LapDistance (0x194380) takes this sub-object in ECX.
struct CRaceProgress
{
    short     rank;                     // 0x000 (racer+0x10D0; compared as a short, lower is ahead)
    char      pad002[0x08 - 0x2];
    int       finishReason;             // 0x008 (racer+0x10D8) how the race ended for this racer, 0 = still racing
    float     time;                   // 0x00C (racer+0x10DC) race time (CBoostBar::TryStart)
    char      pad010[0x14 - 0x10];
    int       lap;                      // 0x014 (racer+0x10E4)
    char      pad018[0xA0 - 0x18];
    bool      finished;                 // 0x0A0 (racer+0x1170; the boost-drain override 0x29810
                                        //        skips a finished racer)
    bool      retired;                  // 0x0A1 (racer+0x1171)
    char      pad0A2[0xC8 - 0xA2];
    struct CRacer *racer;               // 0x0C8 (racer+0x1198) the racer this is part of
    CBoostBar boostBar;                 // 0x0CC (racer+0x119C)
    char      combo[0x264 - 0x124];     // 0x124 (racer+0x11F4) the score combo: Combo(); it goes on to 0x278
    int       message;                 // 0x264 (racer+0x1334) message id shown to the player
    float     messageTime;              // 0x268 (racer+0x1338)
    char      pad26C[0x27C - 0x26C];
    int       state;                    // 0x27C (racer+0x134C) 0 = not racing, 3 = crashed/finished?
    float     startTime;                // 0x280 (racer+0x1350) world time of the start, -1 if none
    char      pad284[0x28C - 0x284];
    float     lapStart;                 // 0x28C distance at the start of the lap, -1 if none
    char      pad290[0x2C4 - 0x290];
    int       numLaps;                  // 0x2C4
    char      pad2C8[0x2D0 - 0x2C8];
    float     startTimer;               // 0x2D0 (racer+0x13A0; 30 in group C modes, 0x28900)
    char      pad2D4[0x324 - 0x2D4];
    struct CRacer *opponent;            // 0x324 (racer+0x13F4) the racer whose result is copied (0x27xxx)
    char      pad328[0x33C - 0x328];
    float     crashTime;                // 0x33C (racer+0x140C) race time at which it last crashed
    char      pad340[0x348 - 0x340];
    float     splitFrac;                // 0x348 fraction through the current split
    int       split;                    // 0x34C current split index
    int       lapIndex;                 // 0x350 a lap index: RaceLength(lapIndex + 1) is the distance at the end of the current lap (0x58F80); relation to `lap` (+0x14) unknown
    char      pad354[0x4BC - 0x354];
    float     lastKickTime;             // 0x4BC (racer+0x158C) the start of the car model's other wobble (0x18DA00), -1 if never
    char      pad4C0[0x4C8 - 0x4C0];
    float     lastHitTime;              // 0x4C8 (racer+0x1598) race time another racer last hit this one, -1 if never
    char      pad4CC[0x4D8 - 0x4CC];
    float     takedownTime[6];          // 0x4D8 (racer+0x15A8) per racer slot: race time this racer last took it down, -1 if never
    char      pad4F0[0x4FC - 0x4F0];
    unsigned char m_15CC;               // 0x4FC (racer+0x15CC) bit 15 of the wall's surface when its car crashed into one
    char      pad4FD[0x506 - 0x4FD];
    bool      takenDown;                // 0x506 (racer+0x15D6) the crash counts for takenDownBy
    char      pad507[0x50C - 0x507];
    struct CRacer *takenDownBy;         // 0x50C (racer+0x15DC)
    char      pad510[0x558 - 0x510];
    bool      wasTouching[6];           // 0x558 (racer+0x1628) touching[] of the frame before (score/score.cpp)
    bool      touching[6];              // 0x55E (racer+0x162E) per racer slot: the cars touch
    char      pad564[0x580 - 0x564];
    int       rubbing;                  // 0x580 (racer+0x1650) index of the racer this one rubs against, -1 if none
    char      pad584[0x5C0 - 0x584];
    float     tradePaintTime;           // 0x5C0 (racer+0x1690) race time of the last trading paint, -1 if never
    char      pad5C4[0x5F4 - 0x5C4];
    float     boost;                    // 0x5F4 (racer+0x16C4) boost bar fill, 0..1
    int       livesLeft;                // 0x5F8 (racer+0x16C8) Road Rage and Eliminator; -1 if not counted
    float     distanceOffset;           // 0x5FC
    short     finalRank;                // 0x600 (racer+0x16D0) the first 0xC8 bytes again, as they were at the end of the race
    char      pad602[0x688 - 0x602];
    char      m_688;                    // 0x688 (racer+0x1758) added up over a crash tournament (CB3TurnBasedCrashChallenge::m_count)
    char      pad689[0x698 - 0x689];
    int       score;                    // 0x698 (racer+0x1768; racerPool[0]'s = g_localCrashScore) event points
    char      pad69C[0x6CC - 0x69C];
    int       driveStage;               // 0x6CC (racer+0x179C) 0 before the start, 1 racing, 2 stopped
    char      pad6D0[0x7D4 - 0x6D0];
    float     gap[6];                   // 0x7D4 (racer+0x18A4) how far each racer is ahead of this one (UpdateRacerGaps)
    char      pad7EC[0x7F4 - 0x7EC];
    struct CRoadSeg *roadSeg;           // 0x7F4 (racer+0x18C4) the road section it is on
    unsigned short roadNode;            // 0x7F8 (racer+0x18C8) the node behind it
    char      pad7FA[2];
    float     roadFrac;                 // 0x7FC (racer+0x18CC) how far from that node to the next, 0..1
    int       roadSlice;                // 0x800 (racer+0x18D0) index into the track's slices, -1 if none
    char      pad804[0x810 - 0x804];
    float     roadDir[4];               // 0x810 (racer+0x18E0) direction of the road: RoadDir()
    char      pad820[0x828 - 0x820];
    bool      visible;                  // 0x828 (racer+0x18F8) the car is drawn
    char      pad829;
    bool      crashing;                 // 0x82A (racer+0x18FA)
    bool      stoppedCrashing;          // 0x82B (racer+0x18FB)
    char      pad82C;
    bool      hornOn;                   // 0x82D (racer+0x18FD) it sounds the horn (an AI driver flashes its headlights)
    char      pad82E;
    unsigned char lightFlags;           // 0x82F (racer+0x18FF) lights of the car model
    char      pad830[0x850 - 0x830];
    int       kind;                     // 0x850 (racer+0x1920) 0 = human player?, 2 = AI-controlled
    char      pad854[0x8A0 - 0x854];
    int       snapA;                    // 0x8A0 (racer+0x1970) the car's id, low and high half (CarId())
    int       snapB;                    // 0x8A4 (racer+0x1974)
    char      pad8A8[0x8B0 - 0x8A8];
    int       carCategory;              // 0x8B0 (racer+0x1980) the car's category: CModelBase's m_carCategory (vehicle/vehiclemodel.h)
    unsigned short name[16];            // 0x8B4 (racer+0x1984) the name on its tag and in the lists (length not checked)
    char      pad8D4[0x8D8 - 0x8D4];
    bool      active;                   // 0x8D8 (racer+0x19A8) takes part: its car is stepped
    char      pad8D9[0x8DB - 0x8D9];
    bool      atReplayPlace;            // 0x8DB (racer+0x19AB) drawn at the replay's place, not at the car's
    char      pad8DC[0x8EC - 0x8DC];
    char      slot;                     // 0x8EC (racer+0x19BC) index into g_racerSlots (signed)
    char      pad8ED;
    bool      m_19BE;                   // 0x8EE (racer+0x19BE) the crash of its car ends (CVehicle::StopCrashing)
    char      pad8EF[0x9C8 - 0x8EF];
    CRacerAI *ai;                       // 0x9C8 (racer+0x1A98)
    char      pad9CC[0x1370 - 0x9CC];
    struct CCarEntity *aiCar;           // 0x1370 (racer+0x2440) the car (local players and AI drivers)
    char      pad1374[0x1380 - 0x1374];
    int       attackMode;               // 0x1380 (racer+0x2450) AI drivers: CAIOwner::m_attackMode
    char      pad1384[0x138C - 0x1384];
    signed char nextCheckpoint;         // 0x138C (racer+0x245C) AI drivers: index into the speed profile's entries
    char      pad138D[0x1700 - 0x138D];
    int       playerIndex;              // 0x1700 (racer+0x27D0) local player index (indexes
                                        //        g_playerFlows; the game modes test it == 0)
    char      pad1704[0x1708 - 0x1704];
    bool      out;                      // 0x1708 (racer+0x27D8) out of the race (rumble stops)
    char      pad1709[0x1710 - 0x1709];

    // The members of the racer that need more alignment or another type than the declarations above can give them.
    CVec4       &RoadDir() { return *(CVec4 *)roadDir; }
    const CgsID &CarId() const { return *(const CgsID *)&snapA; }
    struct CScoreCombo *Combo() { return (struct CScoreCombo *)combo; }     // score/combo.h

    float LapDistance();                // 0x00194380 (this=ECX, ret XMM0)
    float LapFraction();                // 0x00194430 (this=ECX, ret XMM0) lap progress / lap length, 0 if unset
    // score.cpp. The racer is reached through the back pointer at +0xC8.
    void LinkRacer(struct CRacer *other);       // 0x00197720 (this=ECX, other=EAX)
    bool EitherMet(CRaceProgress *other);       // 0x001941C0 (this=ECX, other=EAX)
    bool TimeSinceMarkA(float margin);          // 0x00198190 (this=EAX, ret 4)
    bool TimeSinceMarkB(float margin);          // 0x001981D0 (this=EAX, ret 4)
    bool TimeSinceMarkC(float margin);          // 0x00198210 (this=EAX, ret 4)
    void SetFinished(int reason);               // 0x001986A0 (this=ESI, reason on the stack, ret 4; ends the racer's race)

    // Distance covered within the current lap, interpolated between splits.
    inline float SplitDistance();
    // LapProgress as a plain function (score.cpp, 0x00194400), which only FlowEntryScore 0x164200 calls.
    // Must stay a second definition; all others use the inline LapProgress.
    float GetLapProgress();
    // 0x00194200 (this=EDX, b=ECX): whether this is ahead of b. Same function as the
    // __fastcall RaceProgressAhead(b, a) in vehicle/raceresults.h.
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
};
typedef char CheckSize_CRaceProgress[sizeof(CRaceProgress) == 0x1710 ? 1 : -1];

struct CRacer                           // 0x27E0 bytes
{
    char          pad0000[0x10];
    float         matrix[16];           // 0x0010 where the car's model is: Matrix()
    void         *model;                // 0x0050 the car's model
    char          pad0054[0x69 - 0x54];
    char          snapFlag;             // 0x0069 sent in the net snapshot
    char          pad006A[0x10D0 - 0x6A];
    CRaceProgress progress;             // 0x10D0

    CMatrix     &Matrix() { return *(CMatrix *)matrix; }    // not a CMatrix: that would move the racers in CRaceState
    const CVec4 &Position() const { return *(const CVec4 *)&matrix[12]; }

    void Retire(int reason);            // 0x0018E050 (this=EAX, ret 4); track/gamedata.cpp calls it
};
typedef char CheckSize_CRacer[sizeof(CRacer) == 0x27E0 ? 1 : -1];

// One measuring point of a lap: its distance from the start line.
struct CSplit
{
    float distance;
    float pad;
};

enum { kMaxRacers = 6 };

// One AI driver as raw storage (the polymorphic view is ai/aicar.h's CAIDriver, 0x2470 bytes).
// The five live inside the race state (0x73F190 = 0x73A184 + 0x500C; the entity manager reaches
// them as 0x60EA00 + 0x130790, counted by numRemote). Must be members of the same object as the counts (0x25850).
struct CAIDriverSlot
{
    char pad0000[0x23F8];
    int  m_23F8;                        // +0x23F8 (0x25850 sets 2 when a racer is released)
    char pad23FC[0x2470 - 0x23FC];
};

// The race in progress, at 0x0073A184: the track's splits and the racers.
struct CRaceState
{
    CSplit  *splits;                    // 0x00 (0x73A184)
    int      numSplits;                 // 0x04 (0x73A188)
    char     pad08[0x0C - 0x08];
    int      f0c;                       // 0x0C (0x73A190) copied into the net snapshot header
    int      f10;                       // 0x10 (0x73A194)
    bool     pointToPoint;              // 0x14 (0x73A198) probably
    char     pad15[0x18 - 0x15];
    int      numRacers;                 // 0x18 (0x73A19C)
    char     pad1C[0x20 - 0x1C];
    int      numActiveRacers;            // 0x20 (0x73A1A4) really all racers still in the race (0x24F10)
    CRacer  *racers[kMaxRacers];        // 0x24 (0x73A1A8)
    int      numLocal;                  // 0x3C (0x73A1C0) local racers
    int      numRemote;                 // 0x40 (0x73A1C4) remote (network) racers
    int      numNet;                    // 0x44 (0x73A1C8) racers driven over the network (vehicle/surfaces.cpp CNetRacerSlot)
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
