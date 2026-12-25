// The race state at 0x0073A184 and its racers (0x27E0 bytes each).
//
// One layout for what were four partial views (header consolidation):
//   - include/hud/racestate.h (CRaceState, CRacer/CRaceProgress, from hud_004/hud_007);
//   - include/gamemodes/gamemode.h and include/gamemodes/racer.h (CRacer: boost, kind, slot);
//   - this header's CRacerRecord (rumble: state, out) and g_racers/g_numLocalRacers;
//   - include/vehicle/netsnapshot.h's CSnapRaceState/CSnapRaceRacer (counts, snapshot words).
// Only fields used by decompiled code are named; the names are placeholders.
#ifndef GAME_RACERS_H
#define GAME_RACERS_H

#include "core/inobject.h"
#include "score/boostbar.h"           // CBoostBar (embedded at +0xCC)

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
    char      pad002[0x0C - 0x2];
    float     time;                     // 0x00C (racer+0x10DC) race time (CBoostBar::TryStart)
    char      pad010[0x14 - 0x10];
    int       lap;                      // 0x014 (racer+0x10E4)
    char      pad018[0xA0 - 0x18];
    bool      finished;                 // 0x0A0 (racer+0x1170; the boost-drain override 0x29810
                                        //        skips a finished racer)
    bool      retired;                  // 0x0A1 (racer+0x1171)
    char      pad0A2[0xCC - 0xA2];
    CBoostBar boostBar;                 // 0x0CC (racer+0x119C)
    char      pad124[0x264 - 0x124];
    int       message;                  // 0x264 (racer+0x1334) message id shown to the player
    float     messageTime;              // 0x268 (racer+0x1338)
    char      pad26C[0x27C - 0x26C];
    int       state;                    // 0x27C (racer+0x134C) 0 = not racing, 3 = crashed/finished?
    char      pad280[0x28C - 0x280];
    float     lapStart;                 // 0x28C distance at the start of the lap, -1 if none
    char      pad290[0x2C4 - 0x290];
    int       numLaps;                  // 0x2C4
    char      pad2C8[0x2D0 - 0x2C8];
    float     startTimer;               // 0x2D0 (racer+0x13A0; 30 in group C modes, 0x28900)
    char      pad2D4[0x324 - 0x2D4];
    struct CRacer *opponent;            // 0x324 (racer+0x13F4) the racer whose result is copied (0x27xxx)
    char      pad328[0x348 - 0x328];
    float     splitFrac;                // 0x348 fraction through the current split
    int       split;                    // 0x34C current split index
    int       lapIndex;                 // 0x350 a lap index: RaceLength(lapIndex + 1) is the distance at the end of the current lap (0x58F80); relation to `lap` (+0x14) unknown
    char      pad354[0x5F4 - 0x354];
    float     boost;                    // 0x5F4 (racer+0x16C4) boost bar fill, 0..1
    char      pad5F8[0x5FC - 0x5F8];
    float     distanceOffset;           // 0x5FC
    char      pad600[0x698 - 0x600];
    int       score;                    // 0x698 (racer+0x1768; racerPool[0]'s = g_73B938) event points
    char      pad69C[0x850 - 0x69C];
    int       kind;                     // 0x850 (racer+0x1920) 0 = human player?, 2 = AI-controlled
    char      pad854[0x8A0 - 0x854];
    int       snapA;                    // 0x8A0 (racer+0x1970) sent in the net snapshot
    int       snapB;                    // 0x8A4 (racer+0x1974)
    char      pad8A8[0x8EC - 0x8A8];
    char      slot;                     // 0x8EC (racer+0x19BC) index into g_racerSlots (signed)
    char      pad8ED[0x9C8 - 0x8ED];
    CRacerAI *ai;                       // 0x9C8 (racer+0x1A98)
    char      pad9CC[0x1700 - 0x9CC];
    int       playerIndex;              // 0x1700 (racer+0x27D0) local player index (indexes
                                        //        g_playerFlows; the game modes test it == 0)
    char      pad1704[0x1708 - 0x1704];
    bool      out;                      // 0x1708 (racer+0x27D8) out of the race (rumble stops)
    char      pad1709[0x1710 - 0x1709];

    float LapDistance();                // 0x00194380 (this=ECX, ret XMM0)
    float LapFraction();                // 0x00194430 (this=ECX, ret XMM0) lap progress / lap length, 0 if unset
    // score.cpp (n2_score; placeholder names). The racer is reached through the back pointer at +0xC8.
    void LinkRacer(struct CRacer *other);       // 0x00197720 (this=ECX, other=EAX)
    bool EitherMet(CRaceProgress *other);       // 0x001941C0 (this=ECX, other=EAX)
    bool TimeSinceMarkA(float margin);          // 0x00198190 (this=EAX, ret 4)
    bool TimeSinceMarkB(float margin);          // 0x001981D0 (this=EAX, ret 4)
    bool TimeSinceMarkC(float margin);          // 0x00198210 (this=EAX, ret 4)
    void Func_1986A0(int reason);               // 0x001986A0 (this=ESI, reason on the stack, ret 4; ends the racer's race)

    // Distance covered within the current lap, interpolated between splits.
    inline float SplitDistance();
    // The plain copy of LapProgress (score.cpp, 0x00194400; this=ECX, ret XMM0). The game has two
    // definitions of this body (RULES R6e): FlowEntryScore 0x164200 calls this one and keeps XMM5
    // across it; the other users expand the inline LapProgress.
    float GetLapProgress();
    // 0x00194200 (this=EDX, b=ECX): whether this is ahead of b. Same function as the
    // __fastcall RaceProgressAhead(b, a) in vehicle/raceresults.h (MERGE: one declaration).
    bool IsAheadOf(const CRaceProgress *b) const;
    // 0x001942F0 (score.cpp; this=EDI, y=ESI, bool in AL; a leaf): whether this racer is ahead of y by split, split
    // fraction, then slot. A member, not a free (x, y) function: only the member form loads both racer pointers
    // before the slot byte as the game does (esc562); callers write x->RacerAhead(y) (esc564).
    bool RacerAhead(CRaceProgress *y);
    // Distance covered since lapStart, or 0 if there is no lap start.
    // Always expanded (esc229): the game expands it everywhere (only 0x164200 calls the plain copy 0x194400).
    // In the whole-program link LTCG kept it out of line in hud_004, then hud_012; that COMDAT was folded (ICF)
    // with GetLapProgress 0x194400, which then left its /ORDER place (0x194400/0x194430 masked-equal).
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
    char          pad0000[0x69];
    char          snapFlag;             // 0x0069 sent in the net snapshot
    char          pad006A[0x10D0 - 0x6A];
    CRaceProgress progress;             // 0x10D0

    void Retire(int reason);            // 0x0018E050 (this=EAX, ret 4); track/gamedata.cpp calls it
};
typedef char CheckSize_CRacer[sizeof(CRacer) == 0x27E0 ? 1 : -1];

struct CSplit
{
    float distance;
    float pad;
};

enum { kMaxRacers = 6 };

// One AI driver as raw storage (the polymorphic view is ai/aicar.h's CAIDriver, 0x2470 bytes).
// The five live inside the race state (0x73F190 = 0x73A184 + 0x500C; the entity manager reaches
// them as 0x60EA00 + 0x130790, counted by numRemote). Being members of the same object as the
// counts is what makes stores to them reload numRemote (0x25850, esc4).
struct CAIDriverSlot
{
    char pad0000[0x23F8];
    int  m_23F8;                        // +0x23F8 (0x25850 sets 2 when a racer is released)
    char pad23FC[0x2470 - 0x23FC];
};

// At 0x0073A184.
struct CRaceState
{
    CSplit  *splits;                    // 0x00 (0x73A184)
    int      numSplits;                 // 0x04 (0x73A188)
    char     pad08[0x0C - 0x08];
    int      f0c;                       // 0x0C (0x73A190) copied into the net snapshot header
    int      f10;                       // 0x10 (0x73A194)
    bool     pointToPoint;              // 0x14 (0x73A198) placeholder meaning
    char     pad15[0x18 - 0x15];
    int      numRacers;                 // 0x18 (0x73A19C)
    char     pad1C[0x20 - 0x1C];
    int      numHumanRacers;            // 0x20 (0x73A1A4) placeholder meaning
    CRacer  *racers[kMaxRacers];        // 0x24 (0x73A1A8)
    int      numLocal;                  // 0x3C (0x73A1C0) local racers
    int      numRemote;                 // 0x40 (0x73A1C4) remote (network) racers
    char     pad44[0x4C - 0x44];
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
