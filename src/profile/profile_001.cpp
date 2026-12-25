// Profile progress tables (config/tu_split.csv tu 19, 0x1AF30-0x1E5F0, .CRT$XCU segment 13).
// 0x1AF30 and 0x1AF40 (FloorF) at the head are header-inline copies, not this module's code.
// Only the small accessors are decompiled so far. Placeholder names.
#include "core/inobject.h"
#include <xtl.h>
#include "game/savegame.h"
#include "core/rdataconst.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"
#include "assets/events.h"
#include "assets/vehicledb.h"
#include "core/conv.h"
#include "frontend/flowscreens.h"
#include "game/racers.h"
#include "cg1/cgsid.h"

// Profile globals (inside the profile block 0x44CB20).
extern int  g_profileCar;               // 0x0044D12C car index (-1 = none)
extern int  g_profileTrackA;            // 0x0044D130 track-variant index (-1 = none)
extern int  g_profileTrackB;            // 0x0044D138
extern bool g_trackOpen[];              // 0x0044D0CC per track
extern bool g_carUnlocked[0x162];       // 0x0044CFC8 (b7x: the first NUM_CARS are the cars, see the names below)
extern int  g_numCarsUnlocked;          // 0x0044D154
// (esc694: must stay a second name. Profile_1BFD0 0x1BFD0 stores these 20 bytes twice, once as g_savedGoalMet;
// under one name the first set of stores is dead and removed, 0 -> 45. In the game the second access path is
// probably the tail of the g_carUnlocked block, 0x44CFC8 + 67.)
#define g_goalDone IN_OBJECT(g_carUnlocked, 0x43, bool (*)[20])  // 0x0044D00B (racestats.h's g_savedGoalMet)
#ifdef B3_WHOLE_PROGRAM
// g19: one object in the whole-program link (the harness driver does the same the other way round): the
// compiler still sees two names (no dead-store removal in 0x1BFD0), the linker one address.
#pragma comment(linker, "/alternatename:?g_goalDone@@3PA_NA=?g_savedGoalMet@@3PA_NA")
#endif
extern int  g_numGoalsDone;             // 0x0044D158

// Track and car lookups elsewhere.
// g_game.trackList (0x004D3000) and CIdList::Find (0x1575F0, this=ECX, ret 8): assets/idlist.h.
#include "assets/idlist.h"
#include "core/maths.h"
#include <math.h>
#include <string.h>
#include "gamemodes/racestats.h"
#include "game/raceobj.h"               // g_race.trackList
#include "assets/trackregion.h"         // TrackRegionAt (Func_1D4C0)
int FindTrackIndex(CgsID id);                                   // 0x158640 (cdecl)
bool IsCarEarned(const SProfileRecord *record, int car);        // 0x1CBC0 (car=EAX, record=ECX)
bool IsGoalDone(const SProfileRecord *record, int goal);        // 0x1D1D0 (record=EDX, goal=EDI)

// Placeholders for 0x1B5C0's callees and data (profile block 0x44CB20).
void Profile_1AF70(SProfileRecord *record);         // 0x1AF70 (record=EDX)
bool Profile_1B2B0(bool *dst);                      // 0x1B2B0 (dst=EDX)
extern bool g_profileCopyA[0x9E * 4];               // 0x0044D240
extern bool g_profileCopyB[0x58 * 4 + 2];           // 0x0044D4B8
extern int  g_profileResets;                        // 0x0044CFC0 (g_profile+4)
extern bool g_cupDone[5];                           // 0x0044D122 (indexed by cup type 1..4)
extern const int g_goalCarTable[20];                // 0x0039FB00
bool Profile_1B3A0(bool *list);                     // 0x1B3A0 (list=EDX)
void UpdateCupFlags();                              // 0x1CED0
extern int g_44D15C;  // 0x0044D15C
extern int g_44D160;  // 0x0044D160

static inline int FindCarIdx(CgsID id)       // inlined copy of FindCarIndex (0x158A60)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carIds[i] == id)
            return i;
    }
    return -1;
}

// RecordBestA/B's view of a record: 36 per-track bests (best[0] at +0x20C or +0x2A0).
struct SBestViewA { char pad[0x20C]; float best[kNumTrackVariants]; };
struct SBestViewB { char pad[0x2A0]; float best[kNumTrackVariants]; };

const CgsID kNoCar = 0x5B55839B95EB4000ui64;

static inline CgsID CarIdOf(int index)
{
    if (index == -1)
        return 0;
    CgsID id;
    if (index < NUM_CARS)
        id = g_carIds[index];
    else
        id = kNoCar;
    return id;
}

// FUNCTION: 0x0001af40
// Out-of-line copy of Floor (core/maths.h). A COMDAT, as in the game: its callers keep no XMM register over the call
// (0xC6720, i2w).
extern inline __declspec(noinline) float FloorF(float x)
{
    return Floor(x);
}

// FUNCTION: 0x0001b5c0
// Reset a profile record and the live tables derived from it (record=EBX; callers keep it there).
bool ResetProfile(SProfileRecord *record)
{
    Profile_1AF70(record);
    memset(g_raceStats.goalMet, 0, 20);
    Profile_1B3A0(g_carUnlocked);
    Profile_1B2B0(g_profileCopyB);
    memcpy(g_profileCopyA, g_carUnlocked, 0x9E * 4);
    ApplyProfile(record);
    memcpy(g_profileCopyB, g_carUnlocked, 0x58 * 4 + 2);
    g_profileResets++;
    return true;
}

struct SClampView { char pad[0x40]; int value; };    // +0x40 of the block 0x1B6F0 works on

// A vehicle's lookup key at +0x28 (the field behind the 0x1B640 search).
struct CVehicleKeyView
{
    char          pad00[0x28];
    int           key;                  // +0x28
    char          pad2C[0x34 - 0x2C];
    CVehicleInfo *info;                 // +0x34
    char          pad38[0x40 - 0x38];
};

// A vehicle class from its vehicles pointer on (0x18 bytes in all).
struct SClassTail
{
    CVehicle *vehicles;                 // +0x10 of the class
    int       numVehicles;              // +0x14
    char      pad08[0x10];
};

// FUNCTION: 0x0001b640
// The id of the first vehicle in the database whose key matches (0 = none).
CgsID __stdcall FindVehicleIdByKey(int key)
{
    for (int g = 0; g < g_vehicleDb->numGroups; g++) {
        CVehicleGroup *group = &g_vehicleDb->groups[g];
        for (int c = 0; c < group->numClasses; c++) {
            CVehicleClass *cls = &group->classes[c];
            int numVehicles = cls->numVehicles;
            for (int i = 0; i < numVehicles; i++) {
                CVehicleKeyView *v = &((CVehicleKeyView *)cls->vehicles)[i];
                if (v->key == key)
                    return v->info->id;
            }
        }
    }
    return 0;
}

// FUNCTION: 0x0001b6f0
// Add to a clamped counter in a profile-like block (this=EAX, amount=ECX).
void AddClamped(SProfileRecord *record, int amount)
{
    SClampView *view = (SClampView *)record;
    view->value += amount;
    int v = view->value;
    v = Max(v, 0);
    v = Min(v, 1999999999);
    view->value = v;
}

// FUNCTION: 0x0001ba00
// The "already beaten" exit is a flag + break (one store of the new best at the end); an early
// `return` from the scan loop put both saves in one block and swapped the ESI/EBX push order (esc90).
void SProfileRecord::RecordBestA(float value, CgsID car, CgsID track)
{
    SBestViewA *view = (SBestViewA *)this;
    int t = FindTrackIndex(track);
    if (value > view->best[t]) {
        bool beaten = false;
        for (int i = 0; i < kNumTrackVariants; i++) {
            if (view->best[i] >= value) {
                beaten = true;
                break;
            }
        }
        if (!beaten) {
            int c = FindCarIdx(car);
            if (c != -1)
                carA = c;
        }
        view->best[t] = value;
    }
}

// FUNCTION: 0x0001baf0
void SProfileRecord::RecordBestB(float value, CgsID car, CgsID track)
{
    SBestViewB *view = (SBestViewB *)this;
    int t = FindTrackIndex(track);
    if (value > view->best[t]) {
        bool beaten = false;
        for (int i = 0; i < kNumTrackVariants; i++) {
            if (view->best[i] >= value) {
                beaten = true;
                break;
            }
        }
        if (!beaten) {
            int c = FindCarIdx(car);
            if (c != -1)
                carB = c;
        }
        view->best[t] = value;
    }
}

// FUNCTION: 0x0001ba90
CgsID SelectedTrackA()
{
    if (g_profileTrackA == -1)
        return 0;
    return g_trackVariants[g_profileTrackA];
}

// FUNCTION: 0x0001bab0
CgsID CarAOf(const SProfileRecord *record)
{
    if (record->carA == -1)
        return 0;
    CgsID id;
    if (record->carA < NUM_CARS)
        id = g_carIds[record->carA];
    else
        id = kNoCar;
    return id;
}

// FUNCTION: 0x0001bb80
CgsID SelectedTrackB()
{
    if (g_profileTrackB == -1)
        return 0;
    return g_trackVariants[g_profileTrackB];
}

// FUNCTION: 0x0001bba0
CgsID CarBOf(const SProfileRecord *record)
{
    if (record->carB == -1)
        return 0;
    CgsID id;
    if (record->carB < NUM_CARS)
        id = g_carIds[record->carB];
    else
        id = kNoCar;
    return id;
}

// FUNCTION: 0x0001bc90
// Mark the goals set in a 20-bit mask as done.
void MarkGoals(SProfileRecord *record, const unsigned *mask)
{
    for (int i = 0; i < 20; i++) {
        if (mask[0x2A] & (1 << i))
            record->goalDone[i] = true;
    }
}

// A member that never uses `this`: its two callers load g_profile for it (h2l).
// FUNCTION: 0x0001bcc0
bool SProfileRecord::IsTrackOpen(CgsID id)
{
    if (g_game.trackList.Find(id) < 0)
        return false;
    int t = FindTrackIndex(id);
    if (t == -1)
        return true;
    return g_trackOpen[t];
}

// FUNCTION: 0x0001bd10
CgsID ProfileCar()
{
    return CarIdOf(g_profileCar);
}

// FUNCTION: 0x0001bd50
// Timestamp in seconds since a year-2000-based epoch of 31-day months (placeholder reading).
void SProfileRecord::Stamp()
{
    SYSTEMTIME t;
    GetSystemTime(&t);
    empty = false;
    timestamp = (((((((unsigned)t.wYear % 100) * 12 + t.wMonth - 1) * 31 + t.wDay - 1) * 24 + t.wHour) * 60
                  + t.wMinute) * 60) + t.wSecond;
}

// 0x44D4FB: copy of the goal flags (inside g_profileCopyB, which starts at 0x44D4B8).
extern bool g_goalDoneCopy[20];
bool AllGoalsDoneFor(int key);                          // 0x1D010 (key=ECX)

// FUNCTION: 0x0001bdb0
// The next cup after `cup` whose goals are done but which still has fewer than five car goals
// done in the copy (-1 = none). The second argument is unused.
int __fastcall NextOpenCup(int cup, int unusedEdx, int unusedStack)
{
    CONV_STACK(unusedStack);
    for (cup++; cup < 4; cup++) {
        if (!AllGoalsDoneFor(cup))
            continue;
        int count = 0;
        for (int i = 0; i < 20; i++) {
            if (g_goalCarTable[i] == cup && g_goalDoneCopy[i])
                count++;
        }
        if (count < 5)
            return cup;
    }
    return -1;
}

// FUNCTION: 0x0001ce70
void UpdateUnlockedCars(const SProfileRecord *record)
{
    g_numCarsUnlocked = 0;
    for (int i = 0; i < NUM_CARS; i++) {
        g_carUnlocked[i] = false;
        if (record->carOwned[i])
            g_carUnlocked[i] = true;
        else
            g_carUnlocked[i] = IsCarEarned(record, i);
        if (g_carUnlocked[i])
            g_numCarsUnlocked++;
    }
}

// FUNCTION: 0x0001ced0
// Flag the cup types of the unlocked events (g_cupDone[1..4]).
void UpdateCupFlags()
{
    for (int i = 0; i < kNumEvents; i++) {
        if (g_eventUnlocked[i]) {
            CgsID id = g_events[i];
            if (id < kNumEventGroups)
                id = g_eventGroups[id][0];
            int slot;
            switch (GetCupType(id)) {
            case 1:
                slot = 1;
                break;
            case 2:
                slot = 2;
                break;
            case 3:
                slot = 3;
                break;
            case 4:
                slot = 4;
                break;
            default:
                continue;
            }
            g_cupDone[slot] = true;
        }
    }
}

// FUNCTION: 0x0001d010
// Whether five or more of the goals tied to `key` are done.
bool AllGoalsDoneFor(int key)
{
    int count = 0;
    for (int i = 0; i < 20; i++) {
        if (g_goalCarTable[i] == key && g_goalDone[i])
            count++;
    }
    if (count >= 5)
        return true;
    return false;
}

// FUNCTION: 0x0001d490
void UpdateGoals(const SProfileRecord *record)
{
    g_numGoalsDone = 0;
    for (int i = 0; i < 20; i++) {
        bool done = IsGoalDone(record, i);
        g_goalDone[i] = done;
        if (done)
            g_numGoalsDone++;
    }
}

// ApplyProfile helpers not decompiled yet (placeholder names; conventions from the original).
extern bool g_carUnlocked[0x162];
extern bool g_profileGoalsCopy[20];     // 0x0044D104
extern int  g_profileCompletion;          // 0x0044D1B8
extern int  g_profileScore;             // 0x0044D150
void Profile_1BBE0(SProfileRecord *record);         // 0x1BBE0 (record=EAX)
void __stdcall Profile_1C340(SProfileRecord *record);
void __stdcall Profile_1D4C0(SProfileRecord *record);
void Profile_1DBB0(SProfileRecord *record);         // record=ESI
void Profile_1DE50(SProfileRecord *record);         // record=ESI
void Profile_1D090(SProfileRecord *record);         // record=EAX
void __stdcall Profile_1C9D0(SProfileRecord *record);
void Profile_1CF50(SProfileRecord *record);         // record=ESI

// core/maths.h Min/Max (MMX asm helpers, HAND-ASM there) forced inline: ApplyProfile expands both
// after Floor/MaxF (0x1BF64: movd/pcmpgtd/pand/pandn/por/emms), but calls them out of line when
// they are named directly (esc18: ApplyProfile then differs). The wrappers carry no asm of their own.
static __forceinline int MaxI(int a, int b)
{
    return Max(a, b);
}
static __forceinline int MinI(int a, int b)
{
    return Min(a, b);
}

// FUNCTION: 0x0001be60
// Applies a loaded profile record to the game state, then recomputes the 0-100 profile completion score.
void ApplyProfile(SProfileRecord *record)
{
    Profile_1B3A0(g_carUnlocked);
    Profile_1BBE0(record);
    Profile_1C340(record);
    Profile_1D4C0(record);
    Profile_1DBB0(record);
    Profile_1DE50(record);
    for (int i = 0; i < 20; i++)
        g_profileGoalsCopy[i] = record->goalDone[i];
    Profile_1D090(record);
    UpdateGoals(record);
    UpdateUnlockedCars(record);
    Profile_1C9D0(record);
    UpdateCupFlags();
    Profile_1CF50(record);
    float progress = MaxF((float)(g_profileCompletion + g_numCarsUnlocked - 3), 0.0f);   // esc62: the game loads 0x44D1B8 first
    float curve = (float)pow(2.0, (double)(progress * 0.00421940908f));
    g_profileScore = (int)Floor(curve * g_k3A2928 - g_k3A2928 + 0.5f);
    int score = MaxI(g_profileScore, 0);
    g_profileScore = MinI(score, 100);
}

// Profile helpers with custom conventions (placeholder names).
int Func_1E050();                                       // 0x1E050
// 0x1E1A0 (best=ECX, callee-pop) and 0x1E2B0 (no register inputs): not decompiled yet.
bool __stdcall Func_1E1A0(int best, SProfileRecord *profile, int event);
bool __stdcall Func_1E2B0(SProfileRecord *profile, int entry, int x);
bool __stdcall Func_1E3D0(bool flag, SProfileRecord *record, int region);   // flag=EAX, record=EBX

// The front end's selection: +0x34 points to an entry whose id (+8) names an event or a vehicle.
struct SFeSelectView
{
    char          pad00[0x34];
    CVehicleInfo *info;                 // +0x34
};
// The profile record as 0x1DFC0 sees it: the best level reached per event/vehicle at +0x386/+0x3CF
// and the current selection at +0x380 and +0x494.
struct SSelectView
{
    char pad000[0x380];
    int  bestIndex;                     // +0x380
    char bestLevel;                     // +0x384
    char bestIsEvent;                   // +0x385
    char eventLevel[0x3CF - 0x386];     // +0x386
    char vehicleLevel[0x494 - 0x3CF];   // +0x3CF
    char eventIndex;                    // +0x494
    char vehicleIndex;                  // +0x495
    char eventPicked;                   // +0x496
    char vehiclePicked;                 // +0x497
    char prevEventLevel;                // +0x498
    char prevVehicleLevel;              // +0x499
    char isEvent;                       // +0x49A
};

// Profile total (+0x44) and per-milestone flags (+0x447) as 0x1B760 sees them.
struct SProfileTotalView { char pad00[0x44]; int total; char pad48[0x447 - 0x48]; bool reached[10]; };
extern const signed char g_milestoneTrack[10];  // 0x0039DE40 track index of each milestone
extern const unsigned g_milestoneNeed[10];      // 0x0039DE4C total needed

// FUNCTION: 0x0001b760
// Add to the profile total (clamped) and flag a milestone reached on this track.
void __stdcall ProfileAdd(int delta, SProfileRecord *profile, int a, int b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    SProfileTotalView *view = (SProfileTotalView *)profile;
    view->total += delta;
    int v = view->total;
    v = MaxI(v, 0);
    v = MinI(v, 1999999999);
    view->total = v;
    union { CgsID q; struct { int lo, hi; } d; } id;
    id.d.lo = a;
    id.d.hi = b;
    int track = FindTrackIndex(id.q);
    for (int i = 0; i < 10; i++) {
        int t = g_milestoneTrack[i];
        if (track == t || track == t + 1) {
            if ((unsigned)delta >= g_milestoneNeed[i]) {
                view->reached[i] = true;
                return;
            }
        }
    }
}

// FUNCTION: 0x0001bbe0
// Commit the pending best event/vehicle level (bestIndex/bestLevel) into the level tables and the picked slots.
void Profile_1BBE0(SProfileRecord *record)
{
    SSelectView *r = (SSelectView *)record;
    int index = r->bestIndex;
    if (index == -1)
        return;
    char zero = 0;
    char prev;
    if (r->bestIsEvent != zero) {
        prev = r->eventLevel[index];
        r->prevEventLevel = prev;
        r->eventLevel[index] = r->bestLevel;
        r->eventIndex = (char)r->bestIndex;
        r->isEvent = 1;
        r->eventPicked = r->bestLevel;
    } else {
        prev = r->eventLevel[index];
        r->prevVehicleLevel = prev;
        r->vehicleLevel[index] = r->bestLevel;
        r->vehicleIndex = (char)r->bestIndex;
        r->isEvent = zero;
        r->vehiclePicked = r->bestLevel;
    }
    r->bestIndex = -1;
    r->bestLevel = zero;
}

// FUNCTION: 0x0001dfc0 ?SelectEventOrVehicle@@YAXHPAUSProfileRecord@@@Z
// f38j: the event and vehicle indices are two locals (`event`, `vehicle`) joined in `index` at the end of each arm;
// one `index` reused for both calls gave the isEvent flag ECX and the loaded level EDX (score 9 for 30+ forms).
// Remember the front end's selected event or vehicle at `level` and keep the best level reached.
void SelectEventOrVehicle(int level, SProfileRecord *record)
{
    SSelectView *r = (SSelectView *)record;
    CgsID id = ((SFeSelectView *)g_fe_463C08)->info->id;
    int index;
    int event = FindEvent(id);
    char isEvent;
    int current;
    if (event == -1) {
        int vehicle = FindVehicleIndex(id);
        if (vehicle == -1)
            return;
        isEvent = 0;
        r->isEvent = 0;
        r->vehiclePicked = (char)level;
        r->vehicleIndex = (char)vehicle;
        if (level == 0)
            return;
        current = r->vehicleLevel[vehicle];
        index = vehicle;
    } else {
        isEvent = 1;
        r->isEvent = 1;
        r->eventPicked = (char)level;
        r->eventIndex = (char)event;
        if (level == 0)
            return;
        current = r->eventLevel[event];
        index = event;
    }
    if (current < level) {
        r->bestIndex = index;
        r->bestLevel = (char)level;
        r->bestIsEvent = isEvent;
    }
}

// FUNCTION: 0x0001e180
int __stdcall Func_1E180(SProfileArg unused)
{
    return Func_1E050() / 13;
}

// A vehicle record as 0x1E1A0 sees it: a flag mask at +0x1C and four member keys at +0x24.
struct SVehicleFlagView
{
    char          pad00[0x1C];
    unsigned      flags;                // +0x1C
    char          pad20[4];
    unsigned char members[4];           // +0x24
};
// SVehicleFlagView::flags bits
enum
{
    kVehFlagNeedsPrevEvent = 0x01,      // only after the preceding event
    kVehFlagBonusPick      = 0x04,      // needs a level-3 pick
    kVehFlagLinkedMembers  = 0x08,      // unlocked through one of members[]
    kVehFlagSameClass      = 0x20       // unlocked by an event of the same class
};
enum { kNoMember = 0xFF };

// FUNCTION: 0x0001e1a0 Func_1E1A0
// Whether event `event` is still open to this profile and fits its current pick (bestRank = ECX). esc106: the
// last statement is `return true` (the game's final block is the true epilogue; a trailing `return false` puts
// the false epilogue last), the member-loop hit jumps to it, and every other exit is an early `return false`.
bool __stdcall Func_1E1A0(int bestRank, SProfileRecord *profile, int event)
{
    const SSelectView *p = (const SSelectView *)profile;
    if (!g_eventUnlocked[event])
        return false;
    if (p->eventLevel[event] > 0)
        return false;
    if (g_eventRank[event] == bestRank)
        return true;
    char picked = p->eventPicked;
    if (picked <= 0)
        return false;
    const SVehicleFlagView *vehicle = (const SVehicleFlagView *)FindEventVehicle(event);
    unsigned flags = vehicle->flags;
    if (flags & kVehFlagBonusPick) {
        if (picked != 3 || p->prevEventLevel == picked)
            return false;
    } else if (p->prevEventLevel > 0) {
        return false;
    }
    if ((flags & kVehFlagNeedsPrevEvent) && p->eventIndex != event - 1)
        return false;
    if (flags & kVehFlagLinkedMembers) {
        for (int k = 0; k < 4; k++) {
            if (vehicle->members[k] != kNoMember) {
                CgsID id = FindVehicleIdByKey(vehicle->members[k]);
                if (id != 0) {
                    int memberEvent = FindEvent(id);
                    if (memberEvent != -1 && memberEvent == p->eventIndex)
                        goto linked;
                }
            }
        }
    }
    if (!(flags & kVehFlagSameClass))
        return false;
    if (FindEventClass(p->eventIndex) != FindEventClass(event))
        return false;
linked:
    return true;
}

// FUNCTION: 0x0001e5c0
// Is any slot other than `skip` usable (placeholder reading).
bool Func_1E5C0(SProfileRecord *record, int skip)
{
    for (int i = 0; i < 3; i++) {
        if (i != skip) {
            bool flag = !record->m_49A;
            if (Func_1E3D0(flag, record, i))
                return true;
        }
    }
    return false;
}

// ---- p114_prof ----
// The live profile block (0x44CFC8, g_carUnlocked on): 0x1B2B0 clears the first 0x162 bytes, 0x1B3A0 the rest.
#pragma pack(push, 1)
struct SProfileState
{
    char  head[0x43];                   // +0x000
    int   f43, f47, f4b, f4f, f53;      // +0x043
    char  mid[0x49];                    // +0x057
    char  block[0x64];                  // +0x0A0
    int   a104[9];                      // +0x104
    int   f128, f12c;                   // +0x128
    short f130;                         // +0x130
    int   f132, f136;                   // +0x132
    short f13a;                         // +0x13A
    int   a13c[5];                      // +0x13C
    int   f150, f154;                   // +0x150
    short f158;                         // +0x158
    int   f15a;                         // +0x15A
    char  f15e;                         // +0x15E
    short f15f;                         // +0x15F
    char  f161;                         // +0x161
    char  pad162[2];
    int   car;                          // +0x164 (g_profileCar)
    int   trackA;                       // +0x168
    float f16c;                         // +0x16C
    int   trackB;                       // +0x170
    float f174;                         // +0x174
    int   f178, f17c;                   // +0x178
    int   a180[10];                     // +0x180
    int   t[4][5];                      // +0x1A8
    int   f1f8;                         // +0x1F8
    char  pad1fc[0x274 - 0x1FC];
    int   f274;                         // +0x274
};
#pragma pack(pop)

// FUNCTION: 0x0001b2b0
// Clear the first part of the profile block (dst=EDX). esc319: every run after the head is a byte
// clear loop over a field group (each expands to its own zero, which is why the game re-zeroes EAX
// and alternates EAX/ECX); the head is a memset (mov ecx,N before mov edi: memset; lea edi first: loop).
bool Profile_1B2B0(bool *dst)
{
    SProfileState *s = (SProfileState *) dst;
    memset(s->head, 0, sizeof (s->head));
    char *p = (char *)s;
    for (int i = 0; i < 0x14; i++)
        p[0x43 + i] = 0;
    for (int i = 0; i < (int)sizeof (s->mid); i++)
        s->mid[i] = 0;
    for (int i = 0; i < (int)sizeof (s->block); i++)
        s->block[i] = 0;
    for (int i = 0; i < 0x24; i++)
        p[0x104 + i] = 0;
    for (int i = 0; i < 10; i++)
        p[0x128 + i] = 0;
    for (int i = 0; i < 10; i++)
        p[0x132 + i] = 0;
    for (int i = 0; i < 0x14; i++)
        p[0x13C + i] = 0;
    for (int i = 0; i < 10; i++)
        p[0x150 + i] = 0;
    for (int i = 0; i < 5; i++)
        p[0x15A + i] = 0;
    for (int i = 0; i < 3; i++)
        p[0x15F + i] = 0;
    return true;
}

// FUNCTION: 0x0001b3a0
// Reset the whole profile block to defaults: clears the head part, then sets car/track selections to -1 (none) and zeroes the remaining counters and tables.
bool Profile_1B3A0(bool *profileBlock)
{
    SProfileState *profile = (SProfileState *)profileBlock;
    Profile_1B2B0(profileBlock);
    profile->f16c = 0.0f;
    profile->f174 = 0.0f;
    profile->car = -1;
    profile->trackA = -1;
    profile->trackB = -1;
    profile->f178 = 0;
    profile->f17c = 0;
    profile->t[3][4] = 0;
    for (int i = 0; i < 10; i++)
        profile->a180[i] = 0;
    profile->t[0][4] = 0;
    profile->t[1][4] = 0;
    profile->t[2][4] = 0;
    profile->t[0][0] = 0;
    profile->t[1][0] = 0;
    profile->t[2][0] = 0;
    profile->t[3][0] = 0;
    profile->t[0][1] = 0;
    profile->t[1][1] = 0;
    profile->t[2][1] = 0;
    profile->t[3][1] = 0;
    profile->t[0][2] = 0;
    profile->t[1][2] = 0;
    profile->t[2][2] = 0;
    profile->t[3][2] = 0;
    profile->f1f8 = 0;
    profile->t[0][3] = 0;
    profile->t[1][3] = 0;
    profile->t[2][3] = 0;
    profile->t[3][3] = 0;
    profile->f274 = 0;
    return true;
}

#define g_44D127 IN_OBJECT(g_carUnlocked, 0x15f, bool *)  // 0x0044D127
#define g_44D128 IN_OBJECT(g_carUnlocked, 0x160, bool *)  // 0x0044D128
#define g_44D129 IN_OBJECT(g_carUnlocked, 0x161, bool *)  // 0x0044D129
static inline int FindVehicleSlot(CgsID id)     // inlined copy of the g_vehicleIds search
{
    for (int i = 0; i < kNumVehicleIds; i++) {
        if (g_vehicleIds[i] == id)
            return i;
    }
    return -1;
}
// FUNCTION: 0x0001cf50
// Cup flags from the best levels reached: every event / vehicle at level 3, and the two milestone entries.
__declspec(noinline) void Profile_1CF50(SProfileRecord *record)
{
    SSelectView *r = (SSelectView *)record;
    bool allEvents = true;
    bool allVehicles = true;
    for (int i = 0; i < 0x49; i++) {
        if (r->eventLevel[i] != 3) {
            allEvents = false;
            break;
        }
    }
    for (int i = 0; i < 100; i++) {
        if (r->vehicleLevel[i] != 3) {
            allVehicles = false;
            break;
        }
    }
    g_44D127 = r->eventLevel[FindEvent(0x11E910E5664BF854ui64)] > 0;
    g_44D128 = r->vehicleLevel[FindVehicleSlot(0x1A0F3A891F1A3A94ui64)] > 0;
    if (allVehicles && allEvents)
        g_44D129 = true;
    else
        g_44D129 = false;
}

extern const int g_goalTypes[20];       // 0x0039FBB0
extern const int g_goalTargets[20];     // 0x0039FC00
extern int g_44D14C;
// FUNCTION: 0x0001d1d0
// Whether goal `goal` is reached: a counter of the record (chosen by the goal's type) against its target.
bool IsGoalDone(const SProfileRecord *record, int goal)
{
    bool done = false;
    int value = 0;
    switch (g_goalTypes[goal]) {
    case 0:  value = record->goalCounts[5]; break;
    case 1:  value = record->goalCounts[0]; break;
    case 2:  value = record->goalCounts[3]; break;
    case 3:  value = record->goalCounts[1]; break;
    case 4:  value = record->goalCounts[2]; break;
    case 5:  value = record->goalCounts[4]; break;
    case 6:  value = record->goalCounts[9]; break;
    case 7:  value = record->goalCounts[10]; break;
    case 8:  value = record->goalCounts[11]; break;
    case 9:  value = record->goalCounts[12]; break;
    case 10: value = record->goalCounts[6]; break;
    case 11: value = record->goalCounts[13]; break;
    case 12: value = record->goalCounts[14]; break;
    case 13: value = record->goalCounts[7]; break;
    case 14: value = *(const int *)((const char *)record + 0x200) + g_44D14C; break;
    }
    if (value >= g_goalTargets[goal])
        done = true;
    return done;
}

// FUNCTION: 0x0001d2c0 IsGoalMet
// Whether goal `goal` is reached: the larger of the record's counter and the live race counter (by the goal's type) against its target.
bool IsGoalMet(const CGoalSet *set, int goal)
{
    bool met = false;
    unsigned value = 0;
    const unsigned *live = g_raceStats.counts;
    switch (g_goalTypes[goal]) {
    case 0:  value = live[5] > set->values[5] ? live[5] : set->values[5];  break;
    case 1:  value = live[0] > set->values[0] ? live[0] : set->values[0];  break;
    case 2:  value = live[3] > set->values[3] ? live[3] : set->values[3];  break;
    case 3:  value = live[1] > set->values[1] ? live[1] : set->values[1];  break;
    case 4:  value = live[2] > set->values[2] ? live[2] : set->values[2];  break;
    case 5:  value = live[4] > set->values[4] ? live[4] : set->values[4];  break;
    case 6:  value = live[9] > set->values[9] ? live[9] : set->values[9];  break;
    case 7:  value = live[10] > set->values[10] ? live[10] : set->values[10]; break;
    case 8:  value = live[11] > set->values[11] ? live[11] : set->values[11]; break;
    case 9:  value = live[12] > set->values[12] ? live[12] : set->values[12]; break;
    case 10: value = live[6] > set->values[6] ? live[6] : set->values[6];  break;
    case 11: value = live[13] > set->values[13] ? live[13] : set->values[13]; break;
    case 12: value = live[14] > set->values[14] ? live[14] : set->values[14]; break;
    case 13: value = live[7] > set->values[7] ? live[7] : set->values[7];  break;
    case 14: value = *(const unsigned *)((const char *)set + 0x200) + g_44D14C + *(const unsigned *)((const char *)&g_raceState.racerPool[0] + 0x1138); break;
    }
    if ((int)value >= (int)g_goalTargets[goal])
        met = true;
    return met;
}

// Index of a track variant (the inlined copy of FindTrackIndex, 0x158640): TrackIndexOf in
// assets/trackregion.h (esc167 replaced this TU's private FindVariantIdx and TrackVariantSlot).

// FUNCTION: 0x0001e3d0 Func_1E3D0
// Whether a vehicle (flag) or event of this profile belongs to `region` (flag=EAX, record=EBX, region on the stack).
bool __stdcall Func_1E3D0(bool flag, SProfileRecord *record, int region)
{
    if (flag) {
        int rank = Func_1E050();
        for (int i = 0; i < kNumVehicleIds; i++) {
            if (Func_1E2B0(record, i, rank) && IsInRegion(i, region))
                return true;
        }
        return false;
    }
    int best = -1;
    for (int i = 0; i < kNumEvents; i++) {
        if (g_eventUnlocked[i] && g_eventRank[i] > best)
            best = g_eventRank[i];
    }
    for (int i = 0; i < kNumEvents; i++) {
        if (Func_1E1A0(best, record, i)) {
            CgsID id = g_events[i];
            if (id < kNumEventGroups)
                id = g_eventGroups[id][0];
            if (region == GetTrackRegion(TrackIndexOf(GetEventTrack(id))))
                return true;
        }
    }
    return false;
}

// FUNCTION: 0x0001e4c0 Func_1E4C0
// As Func_1E3D0, but skipping what the profile has marked done (flag=EAX, record=EBX, region on the stack).
extern bool g_44D558[kNumVehicleIds];   // 0x0044D558
extern bool g_44D50F[kNumEvents];       // 0x0044D50F (g_goalDoneCopy+0x14)
// Return true if the profile still has something not yet obtained in the given region: a locked vehicle (carMode) or an event (otherwise).
bool __stdcall Func_1E4C0(bool carMode, SProfileRecord *record, int region)
{
    if (carMode) {
        int rank = Func_1E050();
        for (int vehicle = 0; vehicle < kNumVehicleIds; vehicle++) {
            if (Func_1E2B0(record, vehicle, rank) && IsInRegion(vehicle, region) && !g_44D558[vehicle])
                return true;
        }
        return false;
    }
    int bestRank = -1;
    for (int ev = 0; ev < kNumEvents; ev++) {
        if (g_eventUnlocked[ev] && g_eventRank[ev] > bestRank)
            bestRank = g_eventRank[ev];
    }
    for (int ev = 0; ev < kNumEvents; ev++) {
        if (Func_1E1A0(bestRank, record, ev)) {
            CgsID id = g_events[ev];
            if (id < kNumEventGroups)
                id = g_eventGroups[id][0];
            if (region == GetTrackRegion(TrackIndexOf(GetEventTrack(id))) && !g_44D50F[ev])
                return true;
        }
    }
    return false;
}


// ---- p160_prof ----
#include "frontend/randomunlock.h"

extern const signed char g_rankTable[20];       // 0x0039DD20 (rank within a block of 20 unlockables)
CVehicle      *FindVehicle(int index);          // 0x157760 (cdecl)
CVehicleClass *FindVehicleClass(int index);     // 0x157850 (cdecl)
extern int  g_profilePctA;                      // 0x0044D140
extern int  g_profilePctB;                      // 0x0044D144
extern int  g_numGoalsDoneB;                    // 0x0044D148
extern int  g_44D14C;                           // 0x0044D14C
extern int  g_goalExtraCount;                   // 0x0044D23C
extern bool g_goalExtraCopy[10];                // 0x0044D118

// FUNCTION: 0x0001b4a0
// Counts a race event for the local player into the stats counters (flag selects the alternate
// counter set); counts[14] is the field at +0x4C that racestats.h does not declare.
void CRaceStats::Record(const CRaceEvent *event, bool flag)
{
    if (event->racer != g_raceState.racerPool)
        return;
    if (flag)
        counts[10]++;
    else
        counts[9]++;
    const char *eventBytes = (const char *)event;
    const char *raceBytes = (const char *)&g_raceState;
    if (eventBytes[0x13D9] && *(const char *const *)(eventBytes + 0x13E0)) {
        counts[8]++;
        switch (*(const signed char *)(*(const char *const *)(eventBytes + 0x13E0) + 0x173)) {
        case 1:
            counts[0]++;
            break;
        case 5:
            if (!flag)
                counts[1]++;
            break;
        case 8:
            if (!flag)
                counts[2]++;
            break;
        case 4:
            counts[3]++;
        case 11:
            if (!flag)
                counts[4]++;
            break;
        }
    }
    if (eventBytes[0x13D8] && !flag)
        counts[5]++;
    if (raceBytes[0x1247])
        counts[7]++;
    if (raceBytes[0x1248] && !flag)
        counts[6]++;
    if (*(const int *)(raceBytes + 0x1354) == 2 || *(const int *)(raceBytes + 0x1368) == 2)
        counts[11]++;
    if (*(const int *)(raceBytes + 0x1354) == 3 || *(const int *)(raceBytes + 0x1368) == 3)
        counts[12]++;
    if (*(const int *)(raceBytes + 0x135C) == 5)
        counts[13]++;
    if (raceBytes[0x1246])
        (&counts[0])[14]++;
}

// FUNCTION: 0x0001e050
// Returns the highest rank among the unlocked vehicles (-1 when none are unlocked).
// A vehicle's rank is its rank-table entry (by slot within a group of 20) plus 13 per group.
int Func_1E050()
{
    int bestRank = -1;
    {
        int vehicle = 0;
        while (vehicle < kNumVehicleIds) {
            if (g_unlocked[vehicle]) {
                if ((g_rankTable[vehicle % 20] + vehicle / 20 * 13) > bestRank) {
                    bestRank = g_rankTable[vehicle % 20] + vehicle / 20 * 13;
                }
            }
            vehicle++;
        }
    }
    {
        return bestRank;
    }
}

struct SVehKeys { char pad00[0x1C]; unsigned flags; char pad20[4]; unsigned char keys[4]; };
// FUNCTION: 0x0001e2b0 Func_1E2B0
// Whether vehicle `vehicle` is still open to this profile and fits its current pick (best = rank to match).
bool __stdcall Func_1E2B0(SProfileRecord *profile, int vehicle, int bestRank)
{
    const SSelectView *view = (const SSelectView *)profile;
    if (!g_unlocked[vehicle])
        return false;
    if (view->vehicleLevel[vehicle] > 0)
        return false;
    if (vehicle / 20 * 13 + g_rankTable[vehicle % 20] == bestRank)
        return true;
    signed char picked = view->vehiclePicked;
    if (picked <= 0)
        return false;
    const SVehKeys *veh = (const SVehKeys *)FindVehicle(vehicle);
    unsigned flags = veh->flags;
    if (flags & 4) {
        if (picked != 3)
            return false;
        if (view->prevVehicleLevel == picked)
            return false;
    } else {
        if (view->prevVehicleLevel > 0)
            return false;
    }
    if (flags & 1) {
        if (view->vehicleIndex != vehicle - 1)
            return false;
    }
    if (flags & 8) {
        for (int k = 0; k < 4; k++) {
            if (veh->keys[k] != 0xFF) {
                CgsID id = FindVehicleIdByKey(veh->keys[k]);
                if (id != 0) {
                    int index = FindVehicleIndex(id);
                    if (index != -1 && index == view->vehicleIndex)
                        goto linked;
                }
            }
        }
    }
    if (!(flags & 0x20))
        return false;
    if (FindVehicleClass(view->vehicleIndex) != FindVehicleClass(vehicle))
        return false;
linked:
    return true;
}

// FUNCTION: 0x0001d090
// Copies the ten goal-extra flags at +0x447 of the profile record to the live table and counts the set ones.
void Profile_1D090(SProfileRecord *record)
{
    const bool *savedFlags = (const bool *)record + 0x447;
    g_goalExtraCount = 0;
    for (int i = 0; i < 10; i++) {
        if (savedFlags[i])
            g_goalExtraCount++;
        g_goalExtraCopy[i] = savedFlags[i];
    }
}

// FUNCTION: 0x0001de50
// Computes the record's two percentage stats (each defaults to 50 when its two counts are equal)
// and counts its completed goals.
void Profile_1DE50(SProfileRecord *record)
{
    const unsigned *fields = (const unsigned *)record;
    if (fields[0x200 / 4] == fields[0x208 / 4])
        g_profilePctA = 50;
    else
        g_profilePctA = (int)((float)fields[0x208 / 4] / (float)(fields[0x208 / 4] + fields[0x200 / 4]) * g_k3A2928);
    g_44D14C = 0;
    g_44D14C = fields[0x154 / 4];
    g_44D14C += fields[0x158 / 4];
    g_44D14C += fields[0x15C / 4];
    g_44D14C += fields[0x160 / 4];
    g_44D14C += fields[0x164 / 4];
    g_44D14C += fields[0x168 / 4];
    g_44D14C += fields[0x16C / 4];
    g_44D14C -= fields[0x200 / 4];
    if ((unsigned)g_44D14C == fields[0x204 / 4])
        g_profilePctB = 50;
    else
        g_profilePctB = (int)((float)fields[0x204 / 4] / (float)(fields[0x204 / 4] + g_44D14C) * g_k3A2928);
    g_numGoalsDoneB = 0;
    for (int goal = 0; goal < 20; goal++) {
        if (record->goalDone[goal])
            g_numGoalsDoneB++;
    }
}

// ---- p183_prof ----
extern const int g_vehicleCategory[0x43];       // 0x0039FEA8 (frontend/online/screens_C_vt_003ABECC.h)

// FUNCTION: 0x0001b820
// Credit `amount` to a record's per-category / per-track counters, raise its goal counters to the live race stats and (addToTotal) add it
// to the clamped total at +0x200 (amount=EDI, record=ESI).
void __stdcall Profile_1B820(int amount, SProfileRecord *record, CgsID car, CgsID track, bool addToTotal)
{
    char *base = (char *)record;
    int carIndex = FindCarIndex(car);
    if (carIndex != -1)
    {
        int category = g_vehicleCategory[carIndex];
        ((int *)(base + 0x154))[category] += amount;
    }
    int trackIndex = FindTrackIndex(track);
    if (trackIndex != -1)
        *(int *)(base + 0x170 + trackIndex * 4) += amount;
    const unsigned *stats = g_raceStats.counts;
    unsigned *goal = (unsigned *)(base + 0x344);
    if (stats[0] > goal[0])
        goal[0] = stats[0];
    if (stats[1] > goal[1])
        goal[1] = stats[1];
    if (stats[2] > goal[2])
        goal[2] = stats[2];
    if (stats[3] > goal[3])
        goal[3] = stats[3];
    if (stats[4] > goal[4])
        goal[4] = stats[4];
    if (stats[5] > goal[5])
        goal[5] = stats[5];
    if (stats[6] > goal[6])
        goal[6] = stats[6];
    if (stats[7] > goal[7])
        goal[7] = stats[7];
    if (stats[8] > goal[8])
        goal[8] = stats[8];
    if (stats[9] > goal[9])
        goal[9] = stats[9];
    if (stats[10] > goal[10])
        goal[10] = stats[10];
    if (stats[11] > goal[11])
        goal[11] = stats[11];
    if (stats[12] > goal[12])
        goal[12] = stats[12];
    if (stats[13] > goal[13])
        goal[13] = stats[13];
    if (stats[14] > goal[14])
        goal[14] = stats[14];
    if (addToTotal) {
        int *totalPtr = (int *)(base + 0x200);
        *totalPtr += amount;
        int total = *totalPtr;
        total = Max(total, 0);
        total = Min(total, 1999999999);
        *totalPtr = total;
    }
}

extern const char g_eventSelectable[kNumEvents];    // 0x0039E2A8
extern int g_trackOpenCount;                        // 0x0044D164

static inline int EventMemberCount(CgsID cup)
{
    if (cup < kNumEventGroups)
        return g_eventGroupSizes[(int)cup];
    return 1;
}

static inline CgsID EventMemberOf(CgsID cup, int j)
{
    if (cup < kNumEventGroups)
        return g_eventGroups[(int)cup][j];
    return cup;
}

// FUNCTION: 0x0001c9d0 Profile_1C9D0
// esc338 MATCH: the last 49 points were the count loop, fixed by counting through a view of the
// g_trackOpen block (see below).
// Open the tracks of every unlocked, played event of the record (cups expand to their member events), then count the open tracks.
void __stdcall Profile_1C9D0(SProfileRecord *record)
{
    memset(g_trackOpen, 0, 9 * 4);
    for (int i = 0; i < kNumEvents; i++) {
        if (!g_eventUnlocked[i]) {
            continue;
        } else if (!g_eventSelectable[i]) {
            continue;
        } else if (0 >= ((const SSelectView *) record)->eventLevel[i]) {
            continue;
        }
        int count = EventMemberCount(g_events[i]);
        for (int j = 0; j < count; j++) {
            CgsID event = EventMemberOf(g_events[i], j);
            CgsID track = EventTrackOf(event);
            int index = TrackIndexOf(track);
            if (index != -1) {
                g_trackOpen[index] = true;
            }
        }
    }
    g_trackOpen[4] = true;
    // g_trackOpenCount (0x44D164) sits 0x98 bytes after g_trackOpen in one block: counting through a view of
    // that block keeps the count in memory (`inc dword [0x44D164]` per track), because the open[i] reads may
    // alias it; a separate int global is promoted to a register (esc338).
    struct STrackOpenState { bool open[0x98]; int count; };
    STrackOpenState *s = (STrackOpenState *)g_trackOpen;
    s->count = 0;
    for (int i = 0; i < kNumTrackVariants; ++i) {
        if (s->open[i]) {
            ++s->count;
        }
    }
}

extern int g_44D15C;                    // 0x0044D15C events unlocked
extern int g_44D160;                    // 0x0044D160 vehicles unlocked
extern int g_numGoalsDoneB;             // 0x0044D148
extern int g_goalExtraCount;            // 0x0044D23C

// FUNCTION: 0x0001bfd0
// Debug "unlock everything": every event and vehicle level to 3, every car, goal and extra flag set, all bests 10000, all counters 1000
// (record=EAX).
void Profile_1BFD0(SProfileRecord *record)
{
    char *raw = (char *)record;
    for (int i = 0; i < 0x49; i++) {
        g_eventUnlocked[i] = 1;
        raw[0x386 + i] = 3;
    }
    g_44D15C = 0x49;
    raw[0x494] = 0x48;
    for (int i = 0; i < 100; i++) {
        g_unlocked[i] = 1;
        raw[0x3CF + i] = 3;
    }
    g_44D160 = 100;
    raw[0x495] = 99;
    for (int i = 0; i < NUM_CARS; i++) {
        g_carUnlocked[i] = true;
        record->carOwned[i] = true;
    }
    g_numCarsUnlocked = NUM_CARS;
    for (int i = 0; i < 10; i++)
        raw[0x447 + i] = 1;
    for (int i = 0; i < 20; i++)
        g_savedGoalMet[i] = true;
    g_goalExtraCount = 10;
    g_numGoalsDone = 20;
    for (int i = 0; i < 20; i++)
        record->goalDone[i] = true;
    g_numGoalsDoneB = 20;
    for (int i = 0; i < 20; i++)
        g_goalDone[i] = true;
    for (int i = 0; i < 36; i++) {
        *(int *)(raw + 0x170 + i * 4) = 1000;
        *(float *)(raw + 0x20C + i * 4) = g_k3A340C;
        *(float *)(raw + 0x2A0 + i * 4) = g_k3A340C;
    }
    for (int i = 0; i < 7; i++)
        *(int *)(raw + 0x154 + i * 4) = 1000;
    record->carA = 0;
    record->carB = 0;
    *(int *)(raw + 0x200) = 1000;
    *(int *)(raw + 0x344) = 1000;
    *(int *)(raw + 0x348) = 1000;
    *(int *)(raw + 0x34C) = 1000;
    *(int *)(raw + 0x350) = 1000;
    *(int *)(raw + 0x354) = 1000;
    *(int *)(raw + 0x358) = 1000;
    *(int *)(raw + 0x35C) = 1000;
    *(int *)(raw + 0x360) = 1000;
    *(int *)(raw + 0x364) = 1000;
    *(int *)(raw + 0x368) = 1000;
    *(int *)(raw + 0x36C) = 1000;
    *(int *)(raw + 0x370) = 1000;
    *(int *)(raw + 0x374) = 1000;
    *(int *)(raw + 0x378) = 1000;
    *(int *)(raw + 0x37C) = 1000;
    memcpy(g_profileCopyB, g_carUnlocked, 0x58 * 4 + 2);
}

// FUNCTION: 0x0001c1d0
// Start a fresh profile: restore the live block from copy A, mark every event and vehicle level unset and zero the record's
// goals, owned cars, per-track counters and bests, then snapshot the block into copy B (record=EDX).
void Profile_1C1D0(SProfileRecord *record)
{
    SSelectView *view = (SSelectView *)record;
    char *raw = (char *)record;
    memcpy(g_carUnlocked, g_profileCopyA, 0x9E * 4);
    for (int i = 0; i < 0x49; i++)
        view->eventLevel[i] = (char)0xFF;
    view->eventIndex = (char)0xFF;
    for (int i = 0; i < 100; i++)
        view->vehicleLevel[i] = (char)0xFF;
    view->vehicleIndex = (char)0xFF;
    for (int i = 0; i < 10; i++)
        raw[0x447 + i] = 0;
    for (int i = 0; i < 20; i++)
        record->goalDone[i] = false;
    for (int i = 0; i < 67; i++)
        record->carOwned[i] = false;
    memset(g_savedGoalMet, 0, 20);
    for (int i = 0; i < 36; i++) {
        *(int *)(raw + 0x170 + i * 4) = 0;
        *(float *)(raw + 0x20C + i * 4) = 0.0f;
        *(float *)(raw + 0x2A0 + i * 4) = 0.0f;
    }
    for (int i = 0; i < 7; i++)
        *(int *)(raw + 0x154 + i * 4) = 0;
    *(int *)(raw + 0x200) = 0;
    *(int *)(raw + 0x344) = 0;
    *(int *)(raw + 0x348) = 0;
    *(int *)(raw + 0x34C) = 0;
    *(int *)(raw + 0x350) = 0;
    *(int *)(raw + 0x354) = 0;
    *(int *)(raw + 0x358) = 0;
    *(int *)(raw + 0x35C) = 0;
    *(int *)(raw + 0x360) = 0;
    *(int *)(raw + 0x364) = 0;
    *(int *)(raw + 0x368) = 0;
    *(int *)(raw + 0x36C) = 0;
    *(int *)(raw + 0x370) = 0;
    *(int *)(raw + 0x374) = 0;
    *(int *)(raw + 0x378) = 0;
    *(int *)(raw + 0x37C) = 0;
    memcpy(g_profileCopyB, g_carUnlocked, 0x58 * 4 + 2);
}

#include "core/textbank.h"

// The bounded copy the game inlines three times below: at most n characters, the terminator
// written at dst[n] when the source is longer.
static __forceinline void ProfileCopyName(unsigned short *dst, const unsigned short *src, int n)
{
    unsigned short *end = dst + n;
    *dst = *src;
    while (dst < end) {
        if (*src == 0)
            return;
        src++;
        dst++;
        *dst = *src;
    }
    *end = 0;
}

// FUNCTION: 0x0001af70
// Resets a profile record to a fresh profile: default name ("BURNOUT") and two other default
// strings, all counters and best times cleared, id tables set to -1, record marked empty.
void Profile_1AF70(SProfileRecord *record)
{
    char *base = (char *)record;
    *(float *)(base + 4) = 0.0f;
    ProfileCopyName((unsigned short *)(base + 0x08), g_textBank->strings[0xC8], 8);
    ProfileCopyName((unsigned short *)(base + 0x1A), g_textBank->strings[0x1A4], 8);
    ProfileCopyName((unsigned short *)(base + 0x2C), g_textBank->strings[0x1A5], 8);
    for (int i = 0; i < 2; i++)
        ((int *)(base + 0x40))[i] = 0;
    for (int i = 0; i < 0x43; i++)
        ((int *)(base + 0x48))[i] = 0;
    *(int *)(base + 0x154) = 0;
    *(int *)(base + 0x158) = 0;
    *(int *)(base + 0x15C) = 0;
    *(int *)(base + 0x160) = 0;
    *(int *)(base + 0x164) = 0;
    *(int *)(base + 0x168) = 0;
    *(int *)(base + 0x16C) = 0;
    for (int i = 0; i < 0x24; i++)
        ((int *)(base + 0x170))[i] = 0;
    *(int *)(base + 0x200) = 0;
    *(int *)(base + 0x204) = 0;
    *(int *)(base + 0x208) = 0;
    for (int i = 0; i < 0x24; i++) {
        ((float *)(base + 0x20C))[i] = 0.0f;
        ((float *)(base + 0x2A0))[i] = 0.0f;
    }
    *(int *)(base + 0x29C) = 0;
    *(int *)(base + 0x330) = 0;
    *(int *)(base + 0x334) = 0;
    *(int *)(base + 0x338) = 0;
    *(int *)(base + 0x33C) = 0;
    *(int *)(base + 0x340) = 0;
    *(int *)(base + 0x348) = 0;
    *(int *)(base + 0x34C) = 0;
    *(int *)(base + 0x354) = 0;
    *(int *)(base + 0x358) = 0;
    *(int *)(base + 0x35C) = 0;
    *(int *)(base + 0x360) = 0;
    *(int *)(base + 0x364) = 0;
    *(int *)(base + 0x368) = 0;
    *(int *)(base + 0x378) = 0;
    *(int *)(base + 0x37C) = 0;
    *(int *)(base + 0x344) = 0;
    *(int *)(base + 0x350) = 0;
    *(int *)(base + 0x370) = 0;
    *(int *)(base + 0x374) = 0;
    *(int *)(base + 0x36C) = 0;
    for (int i = 0; i < 0x49; i++)
        base[0x386 + i] = (char)0xFF;
    for (int i = 0; i < 0x64; i++)
        base[0x3CF + i] = (char)0xFF;
    for (int i = 0; i < 20; i++)
        record->goalDone[i] = false;
    for (int i = 0; i < 10; i++)
        base[0x447 + i] = 0;
    for (int i = 0; i < 67; i++)
        record->carOwned[i] = false;
    base[0x384] = 0;
    *(int *)(base + 0x380) = -1;
    record->empty = true;
    base[0x494] = (char)0xFF;
    base[0x495] = (char)0xFF;
    base[0x496] = (char)0xFF;
    base[0x497] = (char)0xFF;
    base[0x498] = (char)0xFF;
    base[0x499] = (char)0xFF;
    record->m_49A = true;
}

extern const CgsID g_carUnlockEvents[]; // 0x003A0620 the event that unlocks a car, by rank
extern int  g_44D1BC;                   // 0x0044D1BC (g_44D14C and g_numGoalsDone 0x0044D158 are declared above)
extern int  g_44D168;                   // 0x0044D168
struct SRegionCount { int byLevel[4]; int total; };     // 0x14: entries by best level 1..3, all entries
extern SRegionCount g_regionSplit[6];   // 0x0044D1C4 [2 * region] events, [2 * region + 1] vehicles
#define g_fe_44D00B IN_OBJECT(g_carUnlocked, 0x43, char (*)[20])  // 0x0044D00B
#define g_fe_44D0FA IN_OBJECT(g_carUnlocked, 0x132, char (*)[10])  // 0x0044D0FA

// The unlock argument of car `car`: the event index for kinds 1/2, else its g_carRank value (0 for no car).
static inline int CarUnlockArg(int car)
{
    if (car == -1 || car >= NUM_CARS)
        return 0;
    int kind = g_carClass[car];
    int arg = (kind == 2 || kind == 1) ? FindEvent(g_carUnlockEvents[g_carRank[car]]) : g_carRank[car];
    return arg;
}

// The unlock kind of car `car` (0 = always earned, also for no car).
static inline unsigned CarUnlockKind(int car)
{
    if (car == -1 || car >= NUM_CARS)
        return 0;
    return g_carClass[car];
}

// FUNCTION: 0x0001cbc0 IsCarEarned
// h8p 283 -> MATCH: every kind sets `earned` and breaks to one return (the bool then lives in AL and `arg` in ECX, and
// EBX is saved only at the switch), the counters are tested as `counter >= arg`, CarUnlockArg selects its value with one
// `?:` into a local (the game's `mov eax,[rank]; mov ecx,eax`), and the flag loops of kinds 0xC / 0xD leave through a
// goto (`break` unrolls the loop, `earned = false; break;` jumps to the other fail exit). `bool all` loop helpers: 74-87.
// Notes from before the match:
// w51i (283, unchanged): escadd.py --each over g_carClass/g_carRank/g_eventUnlocked/g_44D1BC/g_44D168/g_fe_44D*/g_numGoalsDone moved
// nothing. The game's only caller (UpdateUnlockedCars 0x1CE70) holds record in EDI and still calls with `mov ecx,edi`: the callee's
// ECX record is the game's own choice, not the caller's register. The game pushes EBX only in the jump-table dispatch block (the
// default / kind-0 exits pop only EDI/ESI) and its kind 0xC/0xD/0xE blocks sit in table order with `jge 0x1CE79` to the shared
// `pop ebx; pop edi; mov al,1; pop esi; ret`.
// w49k (283, unchanged): the game's layout read from the listing: `xor al,al` (earned = false) before the kind switch, the
// range-checked kind read twice (arg, then the switch), `push ebx` only at the switch (BL = 3 for the loops; the default and
// kind-0 exits pop without it), every `if (cond) return true;` kind is `jcc 0x1CE17` (to the shared exit with AL = 0) then its
// own `pop; mov al,1; pop; ret`, the loop kinds fail to a shared `xor al,al`. Kinds 1/2 + 0xB-0xD in that `earned`/break form
// only (record stays ECX -> EDI copy, nothing lost) 309; with 4/5/6/9/10 too 309 and UpdateUnlockedCars 0x1CE70 +
// ApplyProfile 0x1BE60 are lost (record becomes a direct EDI param: no `mov edi,ecx` at entry, the callee loads EDI).
// w27b (283, unchanged): the game's simple kinds are `if (cond) return true; break;` over a `bool earned = false`
// held in AL (`xor al,al` at 0x1CC11, fail paths jump to the exit with AL still 0: `jb 0x1ce17`), ours `return cond`
// as setcc. Writing kind 1/2 that way scores 288/285, and kinds 4/5/6/9/10 as well LOSE UpdateUnlockedCars and
// ApplyProfile in this harness (the same direct-EDI `record` effect as match_m7): a pinned convention for
// IsCarEarned in the driver is the untried lever.
// NONMATCHING: the game keeps a bool result in AL (`xor al,al` before the kind switch), the argument
// in ECX and the constant 3 in BL (ebx pushed at the switch); ours keeps the argument in EAX and
// returns per case. Every `earned`-variable form tried (match_m7: 10 variants) moved `record` to a
// direct EDI param and cost UpdateUnlockedCars 0x1CE70 and ApplyProfile 0x1BE60 their match.
// Whether car `car` (0..66) is earned under `record`: by its unlock kind g_carClass[car] (0 = always,
// 1 = its event unlocked, 2 = its event won (result 3), 3 = a whole series won, 4/5/10 = counters, ...).
bool IsCarEarned(const SProfileRecord *record, int car)
{
    const unsigned char *r = (const unsigned char *)record;
    int arg = CarUnlockArg(car);
    bool earned = false;
    switch (CarUnlockKind(car)) {
    case 0:
        earned = true;
        break;
    case 2:
        if (r[0x386 + arg] != 3)
            break;
    case 1:
        if (g_eventUnlocked[arg])
            earned = true;
        break;
    case 3: {
        int lo, hi;
        switch (arg) {
        case 0: lo = 0; hi = 10; break;
        case 1: lo = 0x0B; hi = 0x17; break;
        case 2: lo = 0x18; hi = 0x25; break;
        case 3: lo = 0x26; hi = 0x36; break;
        case 4: lo = 0x37; hi = 0x48; break;
        default: lo = 0; hi = 10; break;
        }
        earned = true;
        for (int i = lo; i <= hi; i++) {
            if (r[0x386 + i] != 3) {
                earned = false;
                break;
            }
        }
        break;
    }
    case 4:
        if (*(const unsigned *)(r + 0x40) >= (unsigned)arg)
            earned = true;
        break;
    case 5:
        if ((unsigned)(*(const int *)(r + 0x200) + g_44D14C) >= (unsigned)arg)
            earned = true;
        break;
    case 6:
        if (g_regionSplit[0].byLevel[3] + g_regionSplit[2].byLevel[3] + g_regionSplit[4].byLevel[3] >= arg)    // this order loads the globals as the game does
            earned = true;
        break;
    case 7:
        earned = true;
        for (int i = 0; i < 0x49; i++) {
            if (r[0x386 + i] != 3) {
                earned = false;
                break;
            }
        }
        break;
    case 8:
        earned = true;
        for (int i = 0; i < 100; i++) {
            if (r[0x3CF + i] != 3) {
                earned = false;
                break;
            }
        }
        break;
    case 9:
        if (g_44D1BC >= 0xAD)
            earned = true;
        break;
    case 10:
        if (*(const unsigned *)(r + 0x44) >= (unsigned)arg)
            earned = true;
        break;
    case 0xB:
        earned = true;
        for (int i = 0; i < 20; i++) {
            if (r[0x433 + i] == 0) {
                earned = false;
                break;
            }
        }
        break;
    // Kinds 0xC and 0xD only ever succeed through the counter: when every flag is set the game still leaves
    // `earned` false (0x1CDC1, 0x1CDF1).
    case 0xC:
        earned = false;
        if (g_numGoalsDone >= 20) {
            earned = true;
            break;
        }
        for (int i = 0; i < 20; i++) {
            if (!g_fe_44D00B[i])
                goto done;
        }
        break;
    case 0xD:
        earned = false;
        if (g_44D168 >= 10) {
            earned = true;
            break;
        }
        for (int i = 0; i < 10; i++) {
            if (!g_fe_44D0FA[i])
                goto done;
        }
        break;
    case 0xE:
        earned = true;
        for (int i = 0; i < 10; i++) {
            if (r[0x447 + i] == 0) {
                earned = false;
                break;
            }
        }
        break;
    }
done:
    return earned;
}

// ---- ApplyProfile's unlock passes (NONMATCHING drafts, mvploop12; harness-visible since p557) ----

// An entry of a vehicle-db class (0x40 bytes) as the unlock passes see it. Its info names either an
// event (FindEvent) or a vehicle (g_vehicleIds); info's own first id is the track variant.
struct SUnlockEntry
{
    char          pad00[0x1C];
    unsigned      flags;                // +0x1C 0 = always; 1 = the previous one played; 2 = record+0x40
                                        //       reached `need`; 8 = by keys (0x10: any, else all); 4 = "played"
                                        //       means won; 0x20 = no earlier sibling played; 0x1C00 = mark won
    unsigned      need;                 // +0x20
    unsigned char keys[4];              // +0x24 FindVehicleIdByKey keys (0xFF = none)
    char          pad28[0x34 - 0x28];
    CVehicleInfo *info;                 // +0x34
    char          pad38[0x40 - 0x38];
};
struct SUnlockInfo { CgsID track; CgsID id; };  // CVehicleInfo with its first id named

extern SRegionCount g_regionCounts[4];  // 0x0044D16C (SRegionCount and g_regionSplit: declared above CarUnlockArg)
extern int  g_44D1BC;                   // 0x0044D1BC
extern int  g_44D1C0;                   // 0x0044D1C0
extern int  g_44D168;                   // 0x0044D168
extern int  g_44D15C;                   // 0x0044D15C
extern int  g_44D160;                   // 0x0044D160
extern struct SProfileStats g_profileStats;  // 0x0044D0F0
#define g_44D0F0 IN_OBJECT(g_profileStats, 0, bool (*)[10])  // 0x0044D0F0
#define g_44D0FA IN_OBJECT(g_carUnlocked, 0x132, bool (*)[10])  // 0x0044D0FA
extern float g_44D134;                  // 0x0044D134
extern float g_44D13C;                  // 0x0044D13C
// The special-event flags and region tallies as one block (0x0044D0F0-0x0044D23B): one object, so a store
// through split[] (variable level) or a flag (variable index) may alias the counters and VC keeps each
// increment in place. The gap holds the summary fields other code names separately (g_profileGoalsCopy 0x44D104 .. g_44D160).
struct SProfileStats
{
    bool         specialUnlocked[10];   // 0x0044D0F0 (g_44D0F0)
    bool         specialGold[10];       // 0x0044D0FA (g_44D0FA)
    char         pad104[0x168 - 0x104];
    int          specialWon;            // 0x0044D168 (g_44D168)
    SRegionCount counts[4];             // 0x0044D16C (g_regionCounts)
    int          won;                   // 0x0044D1BC (g_44D1BC)
    int          played;                // 0x0044D1C0 (g_44D1C0)
    SRegionCount split[6];              // 0x0044D1C4 (g_regionSplit)
};
extern SProfileStats g_profileStats;    // 0x0044D0F0 (esc309: was annotated 0x0044D168 = specialWon, 0x78 in)
// g_regionCounts: US, EU, AS, [3] all (its total = entries played). g_regionSplit: per region
// [2r] events, [2r+1] vehicles. g_44D1BC entries won (not reset here), g_44D1C0 entries played,
// g_44D168 special events won, g_44D15C/g_44D160 events/vehicles unlocked, g_44D0F0/g_44D0FA
// special event unlocked/won, g_44D134/g_44D13C the best A/B values.

static inline int VehicleSlot(CgsID id)
{
    for (int i = 0; i < kNumVehicleIds; i++)
        if (g_vehicleIds[i] == id)
            return i;
    return -1;
}
// An unlock entry's vehicle info (its ids).
static __forceinline const SUnlockInfo *EntryInfo(const SUnlockEntry *e)
{
    return (const SUnlockInfo *)e->info;
}
static inline bool UnlockPlayed(char level, unsigned flags)
{
    return (flags & 4) ? level == 3 : level > 0;
}
// Flag 8: the entries named by the keys played (all of them, or any with flag 0x10).
// `any` belongs to the caller: one variable for both expansions, as the game's single stack slot.
static __forceinline bool UnlockByKeys(const SSelectView *r, const SUnlockEntry *e, unsigned &any)
{
    unsigned flags = e->flags;
    bool result = true;
    any = flags & 0x10;
    if (any)
        result = false;
    int k = -1;                         // matching: counted up in the test, so `continue` goes through it
    while (++k < 4) {
        const int &n = k;               // matching: the order of the pointer sum in the loop test
        if (e->keys[n] == 0xFF)
            continue;
        bool played = false;
        CgsID id = FindVehicleIdByKey(e->keys[n]);
        if (id == 0) {
            if (!any)
                continue;
        found:
            result = true;
            break;
        }
        int level = 0;
        int ev = FindEvent(id);
        if (ev == -1) {
            int v = VehicleSlot(id);
            if (v != -1)
                level = r->vehicleLevel[v];
        } else {
            level = r->eventLevel[ev];
        }
        if (flags & 4) {
            if (level == 3)
                played = true;
        } else if (level > 0) {
            played = true;
        }
        if (any) {
            if (played)
                goto found;
        } else if (!played) {
            result = false;
            break;
        }
    }
    return result;
}

// m8v (189 -> 23, plain C++, 98 builds; every stack slot and the count of 485 instructions are the game's): `level = 0` behind the id test (v in EBP)
// with the key loop as `while (++k < 4)` (the game reloads the key pointer at the loop entry, which fixes all slots) 155; keys[] indexed
// through a `const int &` (9 less, measured on a 64 form); both counters cleared behind the two memsets with the first group loop as `if (n > 0) { g = 0; do .. while }`
// 23. Left (10 rows): the first g is stored in front of the `jle` in the game (a volatile read of g_vehicleDb in the test gives it, but
// moves three slots of the vehicle loop: 43; g = 0 in both arms or before the test 23 / 170), the pointer sum in the SECOND key loop
// (`add edx,eax` against `add eax,edx`; its own copy of the helper in six forms: same), and two loads exchanged at the end of
// the vehicle loop (+0x64a) and of its flag 0x20 test (+0x55b; volatile counter stores turn that pair back: 21).
// m7s: `any` volatile and equal arms on UnlockByKeys' r argument: 213.
// m12v (23 kept, 39 forms): BLOCK_BORDER behind the first `g = 0` gives 21 (the +0x55b pair turns as a side effect, so that pair is only
// numbering); left there: the first jle, the second key loop's sum, the +0x64a pair. Second group loop as while / do-while 23, its counter read
// volatile or named 45-203, equal arms on neutral stores 23, a border anywhere in the second loop 148-272.
// m51x (23 kept, 34 builds): `g = 0;` in front of the guard and g_vehicleDb read volatile there gives the game's whole first loop (43); the second
// loop then has one reference less in slot 0x20 and turns its slots 0x2c / 0x30 / 0x34 and two sums. The same without volatile 170.
// FUNCTION: 0x0001c340 (NONMATCHING 23, m8v)
// m16v (23 unchanged, 26 forms): a memset zero shared by both loop counters, `g = zero` and the test puts the first jle in its place, but
// `g` then sits in EDX behind a copy (49); a bool local or `n > g` 144-170; the second loop with `n > g` 27.
// m9v (23 unchanged, 19 forms): the volatile `g` store in both arms or before the test 57-162, the second loop's bound in equal arms
// 151-279, a second UnlockByKeys copy 23-372.
// i9v (289 -> 189): g / c / i / group / cls / e once for both loops 282 (stack slots); a counter cleared between the memsets 261
// (VC still stores it after the second one, as the game does); `any` one variable for both UnlockByKeys expansions 226;
// `level` cleared before FindVehicleIdByKey 189: `any` then stays in its slot (the game's) instead of EBP. Left: that
// `xor ebp,ebp` one call later in the game, `v` in EBP (ours EDI: it meets `level`), the head's zero in EAX for the counters too.
// i1c (289 holds, about 500 climbed forms of UnlockByKeys, the loop heads and the 0x20 test together): 287 at best, with shared g / c / i.
// h18c (289 holds, 17 forms of the head): both counters cleared before the second memset 271 (not kept, h9c's reason), through
// references / pointers / a chained zero 289-297, one g / c / i for both loops 287, `g` as the zero 332.
// h16c (301 -> 289, about 45 forms): UnlockByKeys sets `result` before it reads flag 0x10 (the game stores the byte first:
// 0x1C474 / 0x1C479, 0x1C7A3 / 0x1C7A8), e->flags read again for the 0x20 test (-2). Not better: one counter shared by both
// loops 295, each loop in an inline helper 291, no `cls` / `group` pointer 340 / 313, `any` as int / after the test 291.
// h9c (301, no change): g_44D15C cleared before the second memset 283, with e->flags re-read in the vehicle loop 281; not kept,
// the game clears both counters after the two memsets.
// h8p (301, no change): 516 climbed forms (g / c / i shared or per loop, UnlockByKeys with a bool / unsigned / re-read
// `any`, a level-of-id helper, the played test as `?:` or gotos) reach 274 at best without the game's frame; not kept.
// w51i (308 -> 301, harness only): g_44D15C / g_44D160 are escaped in harness/profile/profile_001.drv.cpp (harness_escape_w51i):
// the game stores them BEFORE `cmp [ecx+8],eax` (an escaped global may alias the vehicle db, so the compare is not hoisted above
// the stores); ours loaded numGroups first. Still left: `mov esi,[ecx+8]; xor edx,edx` (the game compares the memory operand
// against the zero register EAX and stores that EAX to the g slot). Function-scope g / c / i shared by both loops (the game's
// g, c, i slots are shared: 0x28 / 0x24 / 0x18 in both loops) scored 312 (worse), escaping g_eventUnlocked changed nothing.
// w49k (308, unchanged; analysed): skeleton diff is 16 mnemonic rows, i.e. structure agrees. Remaining: (1) the game stores
// g_44D15C/g_44D160 first and compares `cmp [ecx+8],eax` (the zero register, numGroups not hoisted), ours loads numGroups
// into ESI before the stores and keeps g in EDX with a spill; (2) loop-head padding (`jmp` over `lea esp,[esp]; mov edi,edi`
// in ours, none in the game at +0x41: follows the code size in front of the loop); (3) the flags & 0x10 value is kept in EBP
// by ours, in a slot by the game; (4) slots: game g 0x28 / c 0x24 / offset 0x38, ours 0x34 / 0x30 / 0x20.
// Which events (g_eventUnlocked) and vehicles (g_unlocked) a record has unlocked, from the
// unlock rules of the vehicle database's entries.
void __stdcall Profile_1C340(SProfileRecord *record)
{
    SSelectView *r = (SSelectView *)record;
    unsigned any;
    int g, i, c;
    CVehicleGroup *group;
    CVehicleClass *cls;
    SUnlockEntry *e;
    memset(g_eventUnlocked, 0, kNumEvents);
    memset(g_unlocked, 0, kNumUnlockables);
    g_44D15C = 0;
    g_44D160 = 0;
    // matching: the test in front, `g = 0` behind it: counters, test and g then share the memset's zero register
    if (g_vehicleDb->numGroups > 0) {
        g = 0;
        do {
            group = &g_vehicleDb->groups[g];
            for (c = 0; c < group->numClasses; c++) {
                cls = &group->classes[c];
                for (i = 0; i < cls->numVehicles; i++) {
                    e = &((SUnlockEntry *)cls->vehicles)[i];
                    int ev = FindEvent(e->info->id);
                    if (ev == -1)
                        continue;
                    if (e->flags & 0x1C00)
                        r->eventLevel[ev] = 3;
                    if (e->flags == 0)
                        g_eventUnlocked[ev] = 1;
                    if (e->flags & 1) {
                        if (ev != 0) {
                            if (r->eventLevel[ev - 1] > 0)
                                g_eventUnlocked[ev] = 1;
                        } else
                            g_eventUnlocked[0] = 1;
                    }
                    if ((e->flags & 2) && *(unsigned *)((char *)record + 0x40) >= e->need)
                        g_eventUnlocked[ev] = 1;
                    if (e->flags & 8)
                        g_eventUnlocked[ev] = UnlockByKeys(r, e, any);
                    if (e->flags & 0x20) {
                        unsigned flags = e->flags;
                        bool result = true;
                        for (int j = 0; j < i; j++) {
                            int ev2 = FindEvent(((SUnlockEntry *)cls->vehicles)[j].info->id);
                            if (ev2 == -1)
                                continue;
                            int level = r->eventLevel[ev2];
                            if (flags & 4) {
                                if (level != 3) {
                                    result = false;
                                    break;
                                }
                            } else if (level > 0) {
                                result = false;
                                break;
                            }
                        }
                        g_eventUnlocked[ev] = result;
                    }
                    if (g_eventUnlocked[ev])
                        g_44D15C++;
                }
            }
        } while (++g < g_vehicleDb->numGroups);
    }
    for (g = 0; g < g_vehicleDb->numGroups; g++) {
        group = &g_vehicleDb->groups[g];
        for (c = 0; c < group->numClasses; c++) {
            cls = &group->classes[c];
            for (i = 0; i < cls->numVehicles; i++) {
                e = &((SUnlockEntry *)cls->vehicles)[i];
                int v = VehicleSlot(e->info->id);
                if (v == -1)
                    continue;
                if (e->flags & 0x1C00)
                    r->vehicleLevel[v] = 3;
                if (e->flags == 0)
                    g_unlocked[v] = 1;
                if (e->flags & 1) {
                    if (v != 0) {
                        if (r->vehicleLevel[v - 1] > 0 && g_unlocked[v - 1])
                            g_unlocked[v] = 1;
                    } else
                        g_unlocked[0] = 1;
                }
                if ((e->flags & 2) && *(unsigned *)((char *)record + 0x40) >= e->need)
                    g_unlocked[v] = 1;
                if (e->flags & 8)
                    g_unlocked[v] = UnlockByKeys(r, e, any);
                if (e->flags & 0x20) {
                    unsigned flags = e->flags;
                    bool result = true;
                    for (int j = 0; j < i; j++) {
                        int v2 = VehicleSlot(((SUnlockEntry *)cls->vehicles)[j].info->id);
                        if (v2 == -1)
                            continue;
                        int level = r->vehicleLevel[v2];
                        if (flags & 4) {
                            if (level != 3) {
                                result = false;
                                break;
                            }
                        } else if (level > 0) {
                            result = false;
                            break;
                        }
                    }
                    g_unlocked[v] = result;
                }
                if (g_unlocked[v])
                    g_44D160++;
            }
        }
    }
}

// The region of a track variant from its id's first letter: U 0, E 1, A 2, else 3. GetTrackRegion
// (0x1586A0) inlined: the game reads g_trackVariants[variant] at the call. It is TrackRegionAt in
// assets/trackregion.h (esc167 replaced this TU's private TrackRegion).
static __forceinline void CountLevel(int region, int kind, int level)
{
    g_profileStats.counts[region].byLevel[level]++;
    g_profileStats.counts[3].byLevel[level]++;
    g_profileStats.counts[3].total++;
    g_profileStats.played++;
    g_profileStats.split[region * 2 + kind].byLevel[level]++;
}

// FUNCTION: 0x0001d4c0
// Per-region counts of the events and vehicles (by best level), and the special-event flags.
// esc390: the entry pointer `e` with e->info re-read at each use (119 -> MATCH): the game keeps the
// folded `[base+i+0x34]` load plus a dead `add eax,ebp` (loop 1) / an unfolded `add eax,ebx` (loop 2).
void __stdcall Profile_1D4C0(SProfileRecord *record)
{
    SSelectView *r = (SSelectView *)record;
    SProfileStats &s = g_profileStats;
    int g, i, c;
    CVehicleGroup *group;
    s.counts[0].byLevel[0] = 0;
    s.counts[1].byLevel[0] = 0;
    s.counts[2].byLevel[0] = 0;
    s.counts[3].byLevel[0] = 0;
    s.split[0].byLevel[0] = 0;
    s.split[1].byLevel[0] = 0;
    s.split[2].byLevel[0] = 0;
    s.split[3].byLevel[0] = 0;
    s.split[4].byLevel[0] = 0;
    s.split[5].byLevel[0] = 0;
    s.counts[0].byLevel[1] = 0;
    s.counts[1].byLevel[1] = 0;
    s.counts[2].byLevel[1] = 0;
    s.counts[3].byLevel[1] = 0;
    s.split[0].byLevel[1] = 0;
    s.split[1].byLevel[1] = 0;
    s.split[2].byLevel[1] = 0;
    s.split[3].byLevel[1] = 0;
    s.split[4].byLevel[1] = 0;
    s.split[5].byLevel[1] = 0;
    s.counts[0].byLevel[2] = 0;
    s.counts[1].byLevel[2] = 0;
    s.counts[2].byLevel[2] = 0;
    s.counts[3].byLevel[2] = 0;
    s.split[0].byLevel[2] = 0;
    s.split[1].byLevel[2] = 0;
    s.split[2].byLevel[2] = 0;
    s.split[3].byLevel[2] = 0;
    s.split[4].byLevel[2] = 0;
    s.split[5].byLevel[2] = 0;
    s.counts[0].byLevel[3] = 0;
    s.counts[1].byLevel[3] = 0;
    s.counts[2].byLevel[3] = 0;
    s.counts[3].byLevel[3] = 0;
    s.split[0].byLevel[3] = 0;
    s.split[1].byLevel[3] = 0;
    s.split[2].byLevel[3] = 0;
    s.split[3].byLevel[3] = 0;
    s.split[4].byLevel[3] = 0;
    s.split[5].byLevel[3] = 0;
    s.counts[0].total = 0;
    s.counts[1].total = 0;
    s.counts[2].total = 0;
    s.counts[3].total = 0;
    s.played = 0;
    s.specialWon = 0;
    s.split[0].total = 0;
    s.split[1].total = 0;
    s.split[2].total = 0;
    s.split[3].total = 0;
    s.split[4].total = 0;
    s.split[5].total = 0;
    for (g = 0; g < g_vehicleDb->numGroups; g++) {
        group = &g_vehicleDb->groups[g];
        for (c = 0; c < group->numClasses; c++) {
            CVehicleClass *cls = &group->classes[c];
            for (i = 0; i < cls->numVehicles; i++) {
                SUnlockEntry *e = &((SUnlockEntry *)cls->vehicles)[i];
                int ev = FindEvent(((const SUnlockInfo *)e->info)->id);
                if (ev == -1)
                    continue;
                int t = TrackIndexOf(((const SUnlockInfo *)e->info)->track);
                if (t == -1)
                    continue;
                int region = TrackRegionAt(t);
                switch (region) {
                case REGION_US:
                    s.split[0].total++;
                    s.counts[0].total++;
                    break;
                case REGION_EU:
                    s.split[2].total++;
                    s.counts[1].total++;
                    break;
                case REGION_AS:
                    s.split[4].total++;
                    s.counts[2].total++;
                    break;
                }
                bool unlocked = g_eventUnlocked[ev] != 0;
                if (!unlocked)
                    continue;
                int k;
                for (k = 0; k < NUM_SPECIAL_EVENTS; k++)
                    if (ev == FindEvent(g_specialEvents[k])) {
                        s.specialUnlocked[k] = 1;
                        break;
                    }
                int level = r->eventLevel[ev];
                if (level <= 0)
                    continue;
                switch (region) {
                case REGION_US:
                    CountLevel(0, 0, level);
                    break;
                case REGION_EU:
                    CountLevel(1, 0, level);
                    break;
                case REGION_AS:
                    CountLevel(2, 0, level);
                    break;
                default:
                    continue;
                }
                if (level == 3) {
                    s.won++;
                    for (k = 0; k < NUM_SPECIAL_EVENTS; k++)
                        if (ev == FindEvent(g_specialEvents[k])) {
                            s.specialGold[k] = 1;
                            s.specialWon++;
                            break;
                        }
                }
            }
        }
    }
    for (g = 0; g < g_vehicleDb->numGroups; g++) {
        group = &g_vehicleDb->groups[g];
        for (c = 0; c < group->numClasses; c++) {
            CVehicleClass *cls = &group->classes[c];
            for (i = 0; i < cls->numVehicles; i++) {
                SUnlockEntry *e = &((SUnlockEntry *)cls->vehicles)[i];
                int v = VehicleSlot(((const SUnlockInfo *)e->info)->id);
                if (v == -1)
                    continue;
                int t = TrackIndexOf(((const SUnlockInfo *)e->info)->track);
                if (t == -1)
                    continue;
                int region = TrackRegionAt(t);
                switch (region) {
                case REGION_US:
                    s.split[1].total++;
                    s.counts[0].total++;
                    break;
                case REGION_EU:
                    s.split[3].total++;
                    s.counts[1].total++;
                    break;
                case REGION_AS:
                    s.split[5].total++;
                    s.counts[2].total++;
                    break;
                }
                bool unlocked = g_unlocked[v] != 0;
                if (!unlocked)
                    continue;
                int level = r->vehicleLevel[v];
                if (level <= 0)
                    continue;
                switch (region) {
                case REGION_US:
                    CountLevel(0, 1, level);
                    break;
                case REGION_EU:
                    CountLevel(1, 1, level);
                    break;
                case REGION_AS:
                    CountLevel(2, 1, level);
                    break;
                default:
                    continue;
                }
                if (level == 3)
                    s.won++;
            }
        }
    }
}

extern float g_44D134;                 // 0x0044D134 best A value (g_profileTrackA's)
extern float g_44D13C;                  // 0x0044D13C best B value (g_profileTrackB's)

// FUNCTION: 0x0001dbb0
// Scans a profile record for the favourites: the most used car (per-car use counts at record+0x48)
// and the track variants with the best A and B values.
// record=ESI.
void Profile_1DBB0(SProfileRecord *record)
{
    unsigned mostUses = 0;
    g_profileCar = -1;
    int car = 0;
    const unsigned *carUses = (const unsigned *)((const char *)record + 0x48);
    for (; car < 0x43; car++, carUses++)
        if (mostUses < *carUses) {
            g_profileCar = car;
            mostUses = *carUses;
        }
    const SBestViewA *bestA = (const SBestViewA *)record;
    const SBestViewB *bestB = (const SBestViewB *)record;
    g_profileTrackA = -1;
    g_44D134 = 0.0f;
    g_profileTrackB = -1;
    g_44D13C = 0.0f;
    for (int track = 0; track < kNumTrackVariants; track++) {
        if (bestA->best[track] > g_44D134) {
            g_44D134 = bestA->best[track];
            g_profileTrackA = track;
        }
        if (bestB->best[track] > g_44D13C) {
            g_44D13C = bestB->best[track];
            g_profileTrackB = track;
        }
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const signed char g_rankTable[20] = {             // 0x0039DD20
    0, 1, 1, 2, 2, 3, 4, 5, 5, 6, 6, 7, 7, 8, 9, 10, 10, 11, 11, 12,
};
extern const signed char g_milestoneTrack[10] = { 0, 2, 4, 12, 14, 16, 18, 28, 30, 32 }; // 0x0039DE40
extern const signed char g_eventRank[kNumEvents] = {     // 0x0039E2F8
    0, 1, 1, 1, 2, 3, 2, 3, 2, 3, 5, 5, 6, 7, 6, 7, 7, 8, 8, 8, 7, 8, 9, 11, 11, 12, 13, 13, 14, 12, 13, 14, 15, 14, 15,
    15, 16, 18, 18, 20, 21, 21, 22, 19, 19, 20, 22, 21, 22, 23, 22, 23, 23, 24, 26, 26, 27, 27, 28, 28, 29, 29, 31, 30,
    30, 30, 30, 31, 31, 32, 32, 33, 33,
};
extern const int g_eventGroupSizes[kNumEventGroups] = { 3, 3, 3, 3, 4, 4, 4 }; // 0x0039E778
extern const int g_goalCarTable[20] = { 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3 }; // 0x0039FB00
extern const int g_goalTypes[20] = { 0, 1, 10, 6, 11, 12, 13, 2, 3, 6, 8, 4, 5, 10, 7, 9, 14, 6, 7, 14 }; // 0x0039FBB0
extern const int g_goalTargets[20] = { 2, 1, 1, 5, 1, 1, 1, 1, 2, 10, 1, 2, 2, 3, 20, 1, 1500, 15, 40, 2000 }; // 0x0039FC00
char g_eventUnlocked[kNumEvents];                        // 0x0044D01F
char g_unlocked[kNumUnlockables];                        // 0x0044D068
bool g_trackOpen[36];                                    // 0x0044D0CC
SProfileStats g_profileStats;                            // 0x0044D0F0
bool g_profileGoalsCopy[20];                             // 0x0044D104
bool g_goalExtraCopy[10];                                // 0x0044D118
bool g_cupDone[5];                                       // 0x0044D122
int g_profileCar;                                        // 0x0044D12C
int g_profileTrackA;                                     // 0x0044D130
float g_44D134;                                          // 0x0044D134
int g_profileTrackB;                                     // 0x0044D138
float g_44D13C;                                          // 0x0044D13C
int g_profilePctA;                                       // 0x0044D140
int g_profilePctB;                                       // 0x0044D144
int g_numGoalsDoneB;                                     // 0x0044D148
int g_44D14C;                                            // 0x0044D14C
int g_profileScore;                                      // 0x0044D150
int g_numCarsUnlocked;                                   // 0x0044D154
int g_numGoalsDone;                                      // 0x0044D158
int g_44D15C;                                            // 0x0044D15C
int g_44D160;                                            // 0x0044D160
int g_44D168;                                            // 0x0044D168
SRegionCount g_regionCounts[4];                          // 0x0044D16C
int g_profileCompletion;                                 // 0x0044D1B8
int g_44D1BC;                                            // 0x0044D1BC
int g_44D1C0;                                            // 0x0044D1C0
SRegionCount g_regionSplit[6];                           // 0x0044D1C4
int g_goalExtraCount;                                    // 0x0044D23C
bool g_profileCopyA[0x9E * 4];                           // 0x0044D240
bool g_profileCopyB[0x58 * 4 + 2];                       // 0x0044D4B8
bool g_goalDoneCopy[20];                                 // 0x0044D4FB
bool g_44D50F[kNumEvents];                               // 0x0044D50F
bool g_44D558[kNumVehicleIds];                           // 0x0044D558
// ==== end of data ====
