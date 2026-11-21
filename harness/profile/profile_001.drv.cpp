// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/profile/profile_001.cpp.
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
#include "assets/vehicledb.h"
#include "frontend/flowscreens.h"
#include "game/raceobj.h"               // g_race.trackList
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp)();
volatile int g_sink;
volatile int g_s4, g_s5, g_s6;

float FloorF(float x);
CgsID __stdcall FindVehicleIdByKey(int key);
int __fastcall NextOpenCup(int cup, int unusedEdx, int unusedStack);
void SelectEventOrVehicle(int level, SProfileRecord *record);
CVehicleDb *g_vehicleDb;
CLobbySlot *g_fe_463C08;
bool g_goalDoneCopy[20];
// esc103: FindEvent 0x157E60 and FindVehicleIndex 0x157720 only read tables (no calls, no stores), so they are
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
int FindVehicleIndex(CgsID id)
{
    for (int i = 0; i < kNumVehicleIds; i++)
        if (g_vehicleIds[i] == id)
            return i;
    return -1;
}
PIN_FUNC(FindVehicleIndex);
extern int g_trackOpenCount;
extern int g_numGoalsDone;
extern CRaceState g_raceState;
int Func_1E050();
bool __stdcall Func_1E2B0(SProfileRecord *profile, int entry, int x);
extern char g_unlocked[];
extern int g_profilePctA, g_profilePctB, g_numGoalsDoneB, g_goalExtraCount, g_44D14C;
extern bool g_goalExtraCopy[10];
extern int g_numCarsUnlocked;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_trackOpenCount
// esc329: re-escaped g_fe_463C08 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape[] = { &g_vehicleDb, g_goalDoneCopy, &g_numGoalsDone, &g_raceState, g_unlocked, &g_44D14C, &g_profilePctA, &g_profilePctB, &g_numGoalsDoneB, &g_goalExtraCount, g_goalExtraCopy, &g_numCarsUnlocked, &g_fe_463C08 };
void AddClamped(SProfileRecord *record, int amount);
void UpdateCupFlags();
bool AllGoalsDoneFor(int key);
bool Func_1E5C0(SProfileRecord *record, int skip);
CgsID SelectedTrackA();
CgsID CarAOf(const SProfileRecord *record);
CgsID SelectedTrackB();
CgsID CarBOf(const SProfileRecord *record);
void __stdcall ProfileAdd(int delta, SProfileRecord *profile, int a, int b);
extern const signed char g_milestoneTrack[10] = { 1 };
extern const unsigned g_milestoneNeed[10] = { 2 };
void MarkGoals(SProfileRecord *record, const unsigned *mask);
bool __stdcall IsTrackOpen(CgsID id);
CgsID ProfileCar();
void UpdateUnlockedCars(const SProfileRecord *record);
void UpdateGoals(const SProfileRecord *record);
void Profile_1C1D0(SProfileRecord *record);
void Profile_1BFD0(SProfileRecord *record);
void __stdcall Profile_1B820(int amount, SProfileRecord *record, CgsID car, CgsID track, bool flag);

int  g_profileCar, g_profileTrackA, g_profileTrackB;
bool g_trackOpen[64];
bool g_carUnlocked[NUM_CARS];
int  g_numCarsUnlocked;
bool g_goalDone[20];
int  g_numGoalsDone;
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
extern const int g_carClass[NUM_CARS] = { 1, 2, 3 };
extern const int g_carRank[NUM_CARS] = { 1, 2, 3 };
int  g_fe_44D1D0, g_fe_44D1F8, g_fe_44D220;   // 0x44D14C/158/168/1BC are g_44D14C, g_numGoalsDone, g_44D168, g_44D1BC
char g_fe_44D00B[20];
char g_fe_44D0FA[10];

bool g_profileGoalsCopy[20];
int  g_profileCompletion, g_profileScore;
void __fastcall FSink2(int a, bool *b) { g_sink = a; g_s6 = (int)b; g_fp(); }
PIN_FUNC(FSink2);
// 0x1AF70 Profile_1AF70 is the real body now (src/profile/profile_001.cpp); it reads the text bank.
#include "core/textbank.h"
CTextBank *g_textBank;
void *volatile g_escapeTextBank[] = { &g_textBank };
// p557: Profile_1C340 / Profile_1D4C0 are the real (NONMATCHING) bodies now; pinned so ApplyProfile keeps calling them.
void __stdcall Profile_1C340(SProfileRecord *r);
void __stdcall Profile_1D4C0(SProfileRecord *r);
PIN_FUNC(Profile_1C340);
PIN_FUNC(Profile_1D4C0);
float g_44D134, g_44D13C;               // Profile_1DBB0 0x1DBB0 is real (src)
// address-taken in the game: Profile_1DBB0 re-reads the use count after storing g_profileCar and
// stores the best values in the loop (not sunk out of it)
void *volatile harness_escape_1dbb0[] = { &g_profileCar, &g_44D134, &g_44D13C };
// address-taken in the game: Profile_1C9D0 counts the open tracks into g_trackOpenCount in memory
void *volatile harness_escape_1c9d0[] = { g_trackOpen };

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
bool g_profileCopyA[0x9E * 4], g_profileCopyB[0x58 * 4 + 2];
// g_savedGoalMet and g_goalDone are one object in the original (0x44D00B): alias them so the address map is consistent
#pragma comment(linker, "/alternatename:?g_savedGoalMet@@3PA_NA=?g_goalDone@@3PA_NA")
int  g_profileResets;
CRaceStats g_raceStats;
bool g_cupDone[5];
extern const int g_goalCarTable[20] = { 3 };
char g_eventUnlocked[kNumEvents];
extern const char g_eventSelectable[kNumEvents] = { 1 };
int g_trackOpenCount;
extern const int g_eventGroupSizes[kNumEventGroups] = { 3, 2 };
extern const CgsID g_events[kNumEvents] = { 5 };
static const CgsID g_grp0[] = { 9 };
extern const CgsID *const g_eventGroups[kNumEventGroups] = { g_grp0 };
int GetCupType(CgsID id) { CONV_STACK(id); return (int)id + (int)(id >> 32) + g_s5; }
PIN_FUNC(GetCupType);
SProfileRecord g_rec;
unsigned g_mask[0x40];
SProfileRecord *g_goalSetRec;
volatile CgsID g_out;

#include "frontend/randomunlock.h"
char g_unlocked[kNumUnlockables];
extern const signed char g_rankTable[20] = { 1 };
CVehicle *FindVehicle(int index) { g_s4 = index; g_fp(); return (CVehicle *)g_s5; }
PIN_FUNC(FindVehicle);
CVehicleClass *FindVehicleClass(int index) { g_s6 = index; g_fp(); return (CVehicleClass *)g_s4; }
PIN_FUNC(FindVehicleClass);
CRaceState g_raceState;
int g_profilePctA, g_profilePctB, g_numGoalsDoneB, g_goalExtraCount;
int g_44D15C, g_44D160;
// w51i: probe (0x1C340: the game stores g_44D15C/g_44D160 before it compares numGroups, it does not hoist the load)
void *volatile harness_escape_w51i[] = { &g_44D15C, &g_44D160 };
bool g_goalExtraCopy[10];
char IsInRegion(int entry, int region)
{
    CONV_STACK(region);
    g_s6 = entry;
    g_fp();
    return (char)(g_s5 == region);
}
CgsID GetEventTrack(CgsID event) { g_fp(); return event + 1; }
int GetTrackRegion(int index) { g_s4 = index; g_fp(); return g_s5; }
bool g_44D127, g_44D128, g_44D129;
// Profile_1D4C0's data (types as src/auto/b3_profile_profile_001.cpp declares them; SRegionCount lives only there).
struct SRegionCount { int byLevel[4]; int total; };
SRegionCount g_regionCounts[4];         // 0x0044D16C
SRegionCount g_regionSplit[6];          // 0x0044D1C4
int g_44D168, g_44D1BC, g_44D1C0;       // 0x0044D168, 0x0044D1BC, 0x0044D1C0
struct SProfileStats
{
    bool specialUnlocked[10], specialGold[10];
    char pad104[0x168 - 0x104];
    int specialWon;
    SRegionCount counts[4];
    int won, played;
    SRegionCount split[6];
};
SProfileStats g_profileStats;           // 0x0044D0F0
// GLOBAL: 0x0044D0F0 g_profileStats
bool g_44D0F0[10], g_44D0FA[10];        // 0x0044D0F0, 0x0044D0FA
extern const CgsID g_specialEvents[NUM_SPECIAL_EVENTS] = { 1, 2 };   // 0x0039E880
int g_44D14C;
extern const int g_goalTypes[20] = { 1 };
extern const int g_goalTargets[20] = { 2 };
extern const CgsID g_vehicleIds[kNumVehicleIds] = { 3 };
extern const signed char g_eventRank[kNumEvents] = { 5 };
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
bool g_44D558[kNumVehicleIds], g_44D50F[kNumEvents];
bool __stdcall Func_1E1A0(int best, SProfileRecord *profile, int event);
bool __stdcall Func_1E4C0(bool flag, SProfileRecord *record, int region);
CVehicle *FindEventVehicle(int event) { g_s4 = event; g_fp(); return (CVehicle *)g_s5; }
PIN_FUNC(FindEventVehicle);
CVehicleClass *FindEventClass(int event) { g_s6 = event; g_fp(); return (CVehicleClass *)g_s4; }
PIN_FUNC(FindEventClass);
PIN_FUNC(Func_1E180);
extern "C" __declspec(dllexport) void HarnessEntry(CgsID id)
{
    g_out = SelectedTrackA();
    g_out = CarAOf(g_goalSetRec);
    g_out = SelectedTrackB();
    g_out = CarBOf(g_goalSetRec);
    MarkGoals(&g_rec, g_mask);
    if (IsTrackOpen(id))
        g_sink = 1;
    g_out = ProfileCar();
    UpdateUnlockedCars(g_goalSetRec);
    UpdateGoals(g_goalSetRec);
    ApplyProfile(g_goalSetRec);
    g_out = (int)FloorF((float)id);
    g_sink = Func_1E180(ProfileArg(g_goalSetRec));
    ResetProfile(g_goalSetRec);
    AddClamped(g_goalSetRec, g_s4);
    UpdateCupFlags();
    g_sink = AllGoalsDoneFor(g_s5);
    g_goalSetRec->RecordBestA(*(volatile float *)&g_s4, g_out, g_out);
    g_goalSetRec->RecordBestB(*(volatile float *)&g_s5, g_out, g_out);
    g_goalSetRec->Stamp();
    g_sink = Func_1E5C0(g_goalSetRec, g_skip);
    g_sink = Func_1E1A0(g_s4, g_goalSetRec, g_s5);
    g_sink = Func_1E4C0(g_s4 != 0, g_goalSetRec, g_s6);
    g_sink = Func_1E4C0(g_s5 != 0, g_goalSetRec, 1);
    g_sink = Func_1E4C0(g_s6 != 0, g_goalSetRec, 2);
    g_out = FindVehicleIdByKey(g_skip);
    g_sink = NextOpenCup(g_s4, 0, g_s5);
    SelectEventOrVehicle(g_skip, g_goalSetRec);
    Profile_1BFD0(g_goalSetRec);
    ProfileAdd(g_s4, g_goalSetRec, g_s5, g_s6);
    g_raceStats.Record((const CRaceEvent *)g_goalSetRec, g_s5 != 0);
    g_sink = Func_1E2B0(g_goalSetRec, g_s4, g_s5);
    g_sink = Func_1E050();
    Profile_1C1D0(g_goalSetRec);
    g_sink = IsGoalMet((const CGoalSet *)g_goalSetRec, g_s4);
    Profile_1B820(g_s4, g_goalSetRec, g_out, g_out, g_s5 != 0);
}

