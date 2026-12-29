// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/profile/profile.cpp.
#include "assets/idlist.h"
#include "game/savegame.h"
#include "core/rdataconst.h"
extern const float g_k3A2928 = 100.0f;
extern const float g_k3A340C = 10000.0f;
#include "camera/cartables.h"
#include "camera/tracktables.h"
#include "assets/events.h"
#include "gamemodes/racestats.h"
#include <xtl.h>
#include "assets/progressiondata.h"
#include "frontend/flowscreens.h"
#include "game/b3game.h"                // g_race.trackList
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp)();
volatile int g_sink;
volatile int g_s4, g_s5, g_s6;

float FloorF(float x);
CgsID __stdcall FindEventIdByKey(int key);
int __fastcall FindNewTargetGroup(int cup, int unusedEdx, int unusedStack);
void SetChallengeMedalPending(int level, SProfileRecord *record);
// esc103: FindEvent 0x157E60 and FindCrashEventIndex 0x157720 only read tables (no calls, no stores), so they are
// read-only lookups here too (an opaque g_fp() stand-in tells LTCG they write memory).
CgsID g_esc103EventIds[8], g_esc103VehicleIds[100];
void *volatile harness_escape_esc103[] = { g_esc103EventIds, g_esc103VehicleIds };
int FindEvent(CgsID id)
{
    for (int e = 0; e < kNumEvents; e++) {
        CgsID entry = g_events[e];
        if (entry < kNumEventGroups) {
            for (int i = 0; i < g_eventGroupSizes[entry]; i++) {
                if (g_eventGroups[entry][i] == id)
                    return e;
            }
        } else if (entry == id) {
            return e;
        }
    }
    return -1;
}
void *volatile g_pinFindEvent = (void *)(int (*)(CgsID))&FindEvent;
int FindCrashEventIndex(CgsID id)
{
    for (int i = 0; i < kNumCrashEventIds; i++)
        if (g_crashEventIds[i] == id)
            return i;
    return -1;
}
PIN_FUNC(FindCrashEventIndex);
int HighestCrashEventRank();
bool __stdcall IsNewCrashEvent(SProfileRecord *profile, int entry, int x);
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_trackOpenCount
// esc329: re-escaped g_eventRequest.m_series (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape[] = { &g_progressionData, &g_profileCopyB, &g_raceState, &g_eventRequest.m_series };
void IncreaseBurnoutPointTotal(SProfileRecord *record, int amount);
void UpdateSeriesOpen();
bool AllGoalsDoneFor(int key);
bool OtherRegionHasNewEvent(SProfileRecord *record, int skip);
CgsID GetLongestOncomingTrack();
CgsID GetLongestOncomingVehicle(const SProfileRecord *record);
CgsID GetLongestDriftTrack();
CgsID GetLongestDriftVehicle(const SProfileRecord *record);
void __stdcall AddCrashDamage(int delta, SProfileRecord *profile, int a, int b);
// q18x: the tables' own files are assets/vehiclelist.cpp, headlines.cpp, events.cpp and camera/regions.cpp; copies for this harness
extern const signed char g_headlineTracks[10] = { 0, 2, 4, 12, 14, 16, 18, 28, 30, 32 }; // 0x0039DE40
extern const unsigned g_headlineCrashDamage[10] = { 2 };
void MarkSignatureTakedowns(SProfileRecord *record, const unsigned *mask);
CgsID GetFavouriteVehicleID();
void UpdateUnlockedCars(const SProfileRecord *record);
void UpdateGoals(const SProfileRecord *record);
void LockEverything(SProfileRecord *record);
void UnlockEverything(SProfileRecord *record);
void __stdcall IncreaseTakeDownTotal(int amount, SProfileRecord *record, CgsID car, CgsID track, bool flag);

extern const CgsID g_carIds[NUM_CARS] = { 1 };
extern const CgsID g_trackVariants[NUM_TRACKS] = { 2 };
CB3Game g_game;
int CIdList::Find(CgsID id)
{
    CONV_STACK(id);
    g_fp();
    return (int)id;
}
typedef int (CIdList::*PFN_Find)(CgsID);
PIN_METHOD(CIdList, Find, PFN_Find);
int FindTrackIndex(CgsID id)
{
    for (int i = 0; i < NUM_TRACKS; i++) {
        if (g_trackVariants[i] == id)
            return i;
    }
    return -1;
}
PIN_FUNC(FindTrackIndex);
extern const int g_vehicleCategory[0x43] = { 1, 2, 3 };
int FindCarIndex(CgsID id)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carIds[i] == id)
            return i;
    }
    return -1;
}
PIN_FUNC(FindCarIndex);
// IsCarEarned 0x1CBC0 is real (src); its data:
extern const CgsID g_carUnlockEvents[8] = { 0 };
extern const int g_carUnlockKind[NUM_CARS] = { 1, 2, 3 };
extern const int g_carUnlockArg[NUM_CARS] = { 1, 2, 3 };

void __fastcall FSink2(int a, bool *b) { g_sink = a; g_s6 = (int)b; g_fp(); }
PIN_FUNC(FSink2);
// 0x1AF70 ResetProfileRecord is the real body now (src/profile/profile.cpp); it reads the text bank.
#include "core/textbank.h"
void *volatile g_escapeTextBank[] = { &g_textBank };
// p557: EvaluateChallengeUnlocking / EvaluateMedals are the real (NONMATCHING) bodies now; pinned so ApplyProfile keeps calling them.
void __stdcall EvaluateChallengeUnlocking(SProfileRecord *r);
void __stdcall EvaluateMedals(SProfileRecord *r);
PIN_FUNC(EvaluateChallengeUnlocking);
PIN_FUNC(EvaluateMedals);

extern "C" __declspec(naked) void _CIpow()
{
    __asm xor eax, eax
    __asm xor ecx, ecx
    __asm xor edx, edx
    __asm xorps xmm0, xmm0
    __asm xorps xmm1, xmm1
    __asm xorps xmm2, xmm2
    __asm xorps xmm3, xmm3
    __asm xorps xmm4, xmm4
    __asm xorps xmm5, xmm5
    __asm xorps xmm6, xmm6
    __asm xorps xmm7, xmm7
    __asm fstp st(1)
    __asm ret
}
int  g_profileResets;
extern const int g_targetGroup[20] = { 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3 }; // 0x0039FB00
extern const char g_eventSelectable[kNumEvents] = { 1 };
extern const int g_eventGroupSizes[7] = { 3, 3, 3, 3, 4, 4, 4 }; // 0x0039E778
extern const CgsID g_events[kNumEvents] = { 5 };
static const CgsID g_grp0[] = { 9 };
const CgsID *g_eventGroups[kNumEventGroups] = { g_grp0 };
int GetCupType(CgsID id) { CONV_STACK(id); return (int)id + (int)(id >> 32) + g_s5; }
PIN_FUNC(GetCupType);
SProfileRecord g_rec;
unsigned g_mask[0x40];
SProfileRecord *g_goalSetRec;
volatile CgsID g_out;

#include "frontend/randomunlock.h"
extern const signed char g_rankTable[20] = { 0, 1, 1, 2, 2, 3, 4, 5, 5, 6, 6, 7, 7, 8, 9, 10, 10, 11, 11, 12 }; // 0x0039DD20
CChallengeInfo *FindCrashEventChallenge(int index) { g_s4 = index; g_fp(); return (CChallengeInfo *)g_s5; }
PIN_FUNC(FindCrashEventChallenge);
CChallengeGroup *FindCrashEventChallengeGroup(int index) { g_s6 = index; g_fp(); return (CChallengeGroup *)g_s4; }
PIN_FUNC(FindCrashEventChallengeGroup);
char IsInRegion(int entry, int region)
{
    CONV_STACK(region);
    g_s6 = entry;
    g_fp();
    return (char)(g_s5 == region);
}
CgsID GetEventTrack(CgsID event) { g_fp(); return event + 1; }
int GetTrackRegion(int index) { g_s4 = index; g_fp(); return g_s5; }
extern const CgsID g_specialEvents[NUM_SPECIAL_EVENTS] = { 1, 2 };   // 0x0039E880
extern const int g_goalTypes[20] = { 0, 1, 10, 6, 11, 12, 13, 2, 3, 6, 8, 4, 5, 10, 7, 9, 14, 6, 7, 14 }; // 0x0039FBB0
extern const int g_goalTargets[20] = { 2, 1, 1, 5, 1, 1, 1, 1, 2, 10, 1, 2, 2, 3, 20, 1, 1500, 15, 40, 2000 }; // 0x0039FC00
extern const CgsID g_crashEventIds[kNumCrashEventIds] = { 3 };
extern const signed char g_eventRank[73] = {     // 0x0039E2F8
    0, 1, 1, 1, 2, 3, 2, 3, 2, 3, 5, 5, 6, 7, 6, 7, 7, 8, 8, 8, 7, 8, 9, 11, 11, 12, 13, 13, 14, 12, 13, 14, 15, 14, 15,
    15, 16, 18, 18, 20, 21, 21, 22, 19, 19, 20, 22, 21, 22, 23, 22, 23, 23, 24, 26, 26, 27, 27, 28, 28, 29, 29, 31, 30,
    30, 30, 30, 31, 31, 32, 32, 33, 33,
};
void WINAPI GetSystemTime(SYSTEMTIME *t)
{
    const void *volatile esc = t;
    (void)esc;
    t->wYear = (WORD)g_s4; t->wMonth = (WORD)g_s5; t->wDayOfWeek = 0; t->wDay = (WORD)g_s6;
    t->wHour = (WORD)g_s4; t->wMinute = (WORD)g_s5; t->wSecond = (WORD)g_s6; t->wMilliseconds = 0;
    g_fp();
}
PIN_FUNC(GetSystemTime);
volatile int g_skip;
bool __stdcall IsNewRace(int best, SProfileRecord *profile, int event);
bool __stdcall RegionHasJustUnlockedEvent(bool flag, SProfileRecord *record, int region);
CChallengeInfo *FindEventChallenge(int event) { g_s4 = event; g_fp(); return (CChallengeInfo *)g_s5; }
PIN_FUNC(FindEventChallenge);
CChallengeGroup *FindEventChallengeGroup(int event) { g_s6 = event; g_fp(); return (CChallengeGroup *)g_s4; }
PIN_FUNC(FindEventChallengeGroup);
PIN_FUNC(HighestCrashEventGroup);
extern "C" __declspec(dllexport) void HarnessEntry(CgsID id)
{
    g_out = GetLongestOncomingTrack();
    g_out = GetLongestOncomingVehicle(g_goalSetRec);
    g_out = GetLongestDriftTrack();
    g_out = GetLongestDriftVehicle(g_goalSetRec);
    MarkSignatureTakedowns(&g_rec, g_mask);
    if (g_goalSetRec->IsTrackOpen(id))
        g_sink = 1;
    g_out = GetFavouriteVehicleID();
    UpdateUnlockedCars(g_goalSetRec);
    UpdateGoals(g_goalSetRec);
    ApplyProfile(g_goalSetRec);
    g_out = (int)FloorF((float)id);
    g_sink = HighestCrashEventGroup(ProfileArg(g_goalSetRec));
    ResetProfile(g_goalSetRec);
    IncreaseBurnoutPointTotal(g_goalSetRec, g_s4);
    UpdateSeriesOpen();
    g_sink = AllGoalsDoneFor(g_s5);
    g_goalSetRec->UpdateLongestOncoming(*(volatile float *)&g_s4, g_out, g_out);
    g_goalSetRec->UpdateLongestDrift(*(volatile float *)&g_s5, g_out, g_out);
    g_goalSetRec->Stamp();
    g_sink = OtherRegionHasNewEvent(g_goalSetRec, g_skip);
    g_sink = IsNewRace(g_s4, g_goalSetRec, g_s5);
    g_sink = RegionHasJustUnlockedEvent(g_s4 != 0, g_goalSetRec, g_s6);
    g_sink = RegionHasJustUnlockedEvent(g_s5 != 0, g_goalSetRec, 1);
    g_sink = RegionHasJustUnlockedEvent(g_s6 != 0, g_goalSetRec, 2);
    g_out = FindEventIdByKey(g_skip);
    g_sink = FindNewTargetGroup(g_s4, 0, g_s5);
    SetChallengeMedalPending(g_skip, g_goalSetRec);
    UnlockEverything(g_goalSetRec);
    AddCrashDamage(g_s4, g_goalSetRec, g_s5, g_s6);
    g_raceStats.Record((const CRaceEvent *)g_goalSetRec, g_s5 != 0);
    g_sink = IsNewCrashEvent(g_goalSetRec, g_s4, g_s5);
    g_sink = HighestCrashEventRank();
    LockEverything(g_goalSetRec);
    g_sink = IsGoalMet((const CGoalSet *)g_goalSetRec, g_s4);
    IncreaseTakeDownTotal(g_s4, g_goalSetRec, g_out, g_out, g_s5 != 0);
}

