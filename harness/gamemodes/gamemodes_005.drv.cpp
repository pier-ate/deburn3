// Harness driver for src/gamemodes/gamemodes_005.cpp.
#define NEED_GETQUERYVALUE
#define NEED_SLOT63
#define NEED_BOTHKINDZERO
#define HAVE_RESETFORRACE
#define HAVE_SLOT60
#include "core/inobject.h"
#include "gamemodes/moderules.standins.h"
extern const float g_k3A7F34 = 10.0f;   // 0x003A7F34 (rdataconst.h)
#include "game/raceobj.h"
#include "gamemodes/racestats.h"
#include "game/savegame.h"

CB3Game   g_game;                      // 0x004A71A0
void CLink::V00() {}
void CLink::V01() {}
void CLink::V02() {}
void CLink::V03() {}
void CLink::V04() {}
void CLink::V05() {}
int  CLink::GetLapCount() { return 0; }
#define g_modeNoGoalsB IN_OBJECT(g_game, 0x2dbac, CB3GameMode *)  // 0x004D4D4C
#define g_teamRules3 IN_OBJECT(g_game, 0x2dc5c, CB3GameMode *)  // 0x004D4DFC
SProfileRecord *g_profile;              // 0x44CFBC
bool       g_savedGoalMet[kNumGoals];
extern CRaceStats g_raceStats;
void *volatile harness_escape[] = { &g_profile, &g_raceStats, &g_raceState };

// 0x1B4A0 stand-in, shaped like the original: this=EAX, event=EDX, flag in BL (the remaining byte
// register; ECX is the body's temporary), no calls.
unsigned char g_statFlagA, g_statFlagB;
int g_statShift, g_statBits;
void CRaceStats::Record(const CRaceEvent *event, bool flag)
{
    g_statBits <<= g_statShift;         // ECX busy at entry (shift count): event=EDX, flag=BL
    if (event->racer != g_raceState.racerPool)
        return;
    if (flag)
        counts[10]++;
    else
        counts[9]++;
    if (((const char *)event)[0x13D9] && *(int *)((const char *)event + 0x13E0)) {
        counts[8]++;
        if (!flag)
            counts[1]++;
    }
    if (((const char *)event)[0x13D8] && !flag)
        counts[5]++;
    if (g_statFlagA)
        counts[7]++;
    if (g_statFlagB && !flag)
        counts[6]++;
}

// 0x1D2C0 stand-in, shaped like the original: set=EDX, goal=EDI (read at the start and the end),
// ESI and ECX as temporaries, result in AL.
int      g_goalTypes[kNumGoals];        // 0x0039FBB0
unsigned g_goalTargets[kNumGoals];      // 0x0039FC00
bool IsGoalMet(const CGoalSet *set, int goal)
{
    bool met = false;
    unsigned v = 0;
    switch (g_goalTypes[goal]) {
    case 0:
        v = set->values[5];
        if (g_raceStats.counts[13] > v)
            v = g_raceStats.counts[13];
        break;
    case 1:
        v = set->values[0];
        if (g_raceStats.counts[0] > v)
            v = g_raceStats.counts[0];
        break;
    case 2:
        v = set->values[3];
        if (g_raceStats.counts[3] > v)
            v = g_raceStats.counts[3];
        break;
    case 3:
        v = set->values[1];
        if (g_raceStats.counts[1] > v)
            v = g_raceStats.counts[1];
        break;
    case 4:
        v = set->values[2] + g_raceStats.counts[4] + g_raceStats.counts[6];
        break;
    }
    if ((int)v >= (int)g_goalTargets[goal])
        met = true;
    return met;
}

int g_sink;

// 0x278BF / 0x29DFB: overrides that pass their own two stack arguments through.
class CModeCaller : public CB3GameMode
{
public:
    virtual bool V45();
    void Caller(const CRaceEvent *event, CRacer *racer)
    {
        RecordGoals(event, racer);
    }
};
bool CModeCaller::V45() { return false; }
CModeCaller g_modeCaller;

// f8b: RecordGoals 0x242E0 keeps plain thiscall (both arguments pushed by both callers, the overrides 0x278B0 /
// 0x29DF0), so its convention is fixed: pin it. Unpinned, LTCG treats racer as a register-candidate parameter left
// on the stack and loads it into EBP in the entry block; pinned, it is loaded in the block that dominates its uses
// (25 -> MATCH). Why the game keeps the convention fixed is open (it is in no vtable): follow-up in f8b.md.
#include "common/pin.h"
typedef void (CB3GameMode::*PFN_RecordGoals)(const CRaceEvent *, CRacer *);
PIN_METHOD(CB3GameMode, RecordGoals, PFN_RecordGoals);

extern "C" __declspec(dllexport) void HarnessEntry(CModeCaller *mode, const CRaceEvent *e, CRacer *r)
{
    mode->Caller(e, r);
    mode->ResetForRace();
    g_sink += mode->Slot60(g_sink);
}
