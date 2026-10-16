// Profile progress tables (config/tu_split.csv tu 19, 0x1AF30-0x1E5F0, .CRT$XCU segment 13).
// 0x1AF30 and 0x1AF40 (FloorF) at the head are header-inline copies, not this module's code.
// Only the small accessors are decompiled so far. Placeholder names.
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
extern bool g_carUnlocked[NUM_CARS];    // 0x0044CFC8
extern int  g_numCarsUnlocked;          // 0x0044D154
extern bool g_goalDone[20];             // 0x0044D00B (racestats.h's g_savedGoalMet)
extern int  g_numGoalsDone;             // 0x0044D158

// Track and car lookups elsewhere.
// g_trackList (0x004D3000) and CIdList::Find (0x1575F0, this=ECX, ret 8): assets/idlist.h.
#include "assets/idlist.h"
#include "core/maths.h"
#include <math.h>
#include <string.h>
#include "gamemodes/racestats.h"
int FindTrackIndex(CgsID id);                                   // 0x158640 (cdecl)
bool IsCarEarned(const SProfileRecord *record, int car);        // 0x1CBC0 (car=EAX, record=ECX)
bool IsGoalDone(const SProfileRecord *record, int goal);        // 0x1D1D0 (record=EDX, goal=EDI)

// Placeholders for 0x1B5C0's callees and data (profile block 0x44CB20).
void Profile_1AF70(SProfileRecord *record);         // 0x1AF70 (record=EDX)
bool Profile_1B2B0(bool *dst);                      // 0x1B2B0 (dst=EDX)
extern bool g_profileCopyA[0x9E * 4];               // 0x0044D240
extern bool g_profileCopyB[0x58 * 4 + 2];           // 0x0044D4B8
extern int  g_profileResets;                        // 0x0044CFC0 (g_goalSet+4)
extern bool g_cupDone[5];                           // 0x0044D122 (indexed by cup type 1..4)
extern const int g_goalCarTable[20];                // 0x0039FB00
bool Profile_1B3A0(bool *list);                     // 0x1B3A0 (list=EDX)
void UpdateCupFlags();                              // 0x1CED0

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
// Out-of-line copy of Floor (core/maths.h).
float FloorF(float x)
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

// FUNCTION: 0x0001bcc0
bool __stdcall IsTrackOpen(CgsID id)
{
    if (g_trackList.Find(id) < 0)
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
extern bool g_carUnlocked[NUM_CARS];
extern bool g_profileGoalsCopy[20];     // 0x0044D104
extern int  g_profileCount1B8;          // 0x0044D1B8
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
    float n = MaxF((float)(g_profileCount1B8 + g_numCarsUnlocked - 3), 0.0f);   // esc62: the game loads 0x44D1B8 first
    float p = (float)pow(2.0, (double)(n * 0.00421940908f));
    g_profileScore = (int)Floor(p * g_k3A2928 - g_k3A2928 + 0.5f);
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

// FUNCTION: 0x0001dfc0 (NONMATCHING only ecx/edx swap: the isEvent flag lands in ECX and the loaded level in EDX, the game has them the other way round; tried: char/int/bool flag, declaration order, flag re-read from the record, char current [23], per-arm compare + return, inline helper with bool param, level > current [12], constant 3 from the driver, flag stored from the variable, bool preset true, per-arm `>= level` return, levels pointer [13], unsigned char flag, flag set after the stores, `!level`/`level > current` [10]; suspect: allocator tie, maybe the leaf FindEvent/FindVehicleIndex stand-ins' clobber sets (real bodies untried); best score 9)
// Remember the front end's selected event or vehicle at `level` and keep the best level reached.
void SelectEventOrVehicle(int level, SProfileRecord *record)
{
    SSelectView *r = (SSelectView *)record;
    CgsID id = ((SFeSelectView *)g_fe_463C08)->info->id;
    int index = FindEvent(id);
    char isEvent;
    int current;
    if (index == -1) {
        index = FindVehicleIndex(id);
        if (index == -1)
            return;
        isEvent = 0;
        r->isEvent = 0;
        r->vehiclePicked = (char)level;
        r->vehicleIndex = (char)index;
        if (level == 0)
            return;
        current = r->vehicleLevel[index];
    } else {
        isEvent = 1;
        r->isEvent = 1;
        r->eventPicked = (char)level;
        r->eventIndex = (char)index;
        if (level == 0)
            return;
        current = r->eventLevel[index];
    }
    if (current < level) {
        r->bestIndex = index;
        r->bestLevel = (char)level;
        r->bestIsEvent = isEvent;
    }
}

// FUNCTION: 0x0001e180
int __stdcall Func_1E180(int unused)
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

// Whether event `event` is linked to the current pick through its member list or its class.
static __forceinline bool EventLinked(const SVehicleFlagView *v, unsigned flags, const SSelectView *p, int event)
{
    if (flags & 8) {
        for (int k = 0; k < 4; k++) {
            if (v->members[k] != 0xFF) {
                CgsID id = FindVehicleIdByKey(v->members[k]);
                if (id != 0) {
                    int index = FindEvent(id);
                    if (index != -1 && index == p->eventIndex)
                        return true;
                }
            }
        }
    }
    if ((flags & 0x20) && FindEventClass(p->eventIndex) == FindEventClass(event))
        return true;
    return false;
}

// FUNCTION: 0x0001e1a0 Func_1E1A0 (NONMATCHING only block layout: the game keeps the flags&1 'return false' epilogue (edi popped) inline after its test and the class/loop exits jump back to it; ours puts that false epilogue after the true one at the end, plus a loop-align lea; tried: split ifs vs ||, goto label to the first false, wrapping if around the tail, inline/forceinline EventLinked helper with return-expr/goto forms; suspect: source-different false copies merged late (esc33), same as look-alike 0x1E2B0; best score 64)
// Whether event `event` is still open to this profile and fits its current pick (best = ECX).
bool __stdcall Func_1E1A0(int best, SProfileRecord *profile, int event)
{
    const SSelectView *p = (const SSelectView *)profile;
    if (!g_eventUnlocked[event])
        return false;
    if (p->eventLevel[event] > 0)
        return false;
    if (g_eventRank[event] == best)
        return true;
    char picked = p->eventPicked;
    if (picked <= 0)
        return false;
    const SVehicleFlagView *v = (const SVehicleFlagView *)FindEventVehicle(event);
    unsigned flags = v->flags;
    if (flags & 4) {
        if (picked != 3 || p->prevEventLevel == picked)
            return false;
    } else if (p->prevEventLevel > 0) {
        return false;
    }
    if (flags & 1) {
        if (p->eventIndex != event - 1)
            return 0;
    }
    if (EventLinked(v, flags, p, event))
        return true;
    return false;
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

// FUNCTION: 0x0001b2b0 (NONMATCHING only the zero register: the game re-zeroes EAX/ECX after each rep stosd and stores through them (no EBX, no push); here one zero is hoisted into EBX; tried: loops vs explicit stores for the int runs, memset sizes)
// Clear the first part of the profile block (dst=EDX).
bool Profile_1B2B0(bool *dst)
{
    SProfileState *s = (SProfileState *)dst;
    memset(s->head, 0, sizeof(s->head));
    s->f43 = 0;
    s->f47 = 0;
    s->f4b = 0;
    s->f4f = 0;
    s->f53 = 0;
    memset(s->mid, 0, sizeof(s->mid));
    memset(s->block, 0, sizeof(s->block));
    for (int i = 0; i < 9; i++)
        s->a104[i] = 0;
    s->f128 = 0;
    s->f12c = 0;
    s->f130 = 0;
    s->f132 = 0;
    s->f136 = 0;
    s->f13a = 0;
    for (int i = 0; i < 5; i++)
        s->a13c[i] = 0;
    s->f150 = 0;
    s->f154 = 0;
    s->f158 = 0;
    s->f15a = 0;
    s->f15e = 0;
    s->f15f = 0;
    s->f161 = 0;
    return true;
}

// FUNCTION: 0x0001b3a0
// Clear the whole profile block (list=EDX).
bool Profile_1B3A0(bool *list)
{
    SProfileState *s = (SProfileState *)list;
    Profile_1B2B0(list);
    s->f16c = 0.0f;
    s->f174 = 0.0f;
    s->car = -1;
    s->trackA = -1;
    s->trackB = -1;
    s->f178 = 0;
    s->f17c = 0;
    s->t[3][4] = 0;
    for (int i = 0; i < 10; i++)
        s->a180[i] = 0;
    s->t[0][4] = 0;
    s->t[1][4] = 0;
    s->t[2][4] = 0;
    s->t[0][0] = 0;
    s->t[1][0] = 0;
    s->t[2][0] = 0;
    s->t[3][0] = 0;
    s->t[0][1] = 0;
    s->t[1][1] = 0;
    s->t[2][1] = 0;
    s->t[3][1] = 0;
    s->t[0][2] = 0;
    s->t[1][2] = 0;
    s->t[2][2] = 0;
    s->t[3][2] = 0;
    s->f1f8 = 0;
    s->t[0][3] = 0;
    s->t[1][3] = 0;
    s->t[2][3] = 0;
    s->t[3][3] = 0;
    s->f274 = 0;
    return true;
}

extern bool g_44D127, g_44D128, g_44D129;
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
    unsigned v = 0;
    const unsigned *c = g_raceStats.counts;
    switch (g_goalTypes[goal]) {
    case 0:  v = c[5] > set->values[5] ? c[5] : set->values[5];  break;
    case 1:  v = c[0] > set->values[0] ? c[0] : set->values[0];  break;
    case 2:  v = c[3] > set->values[3] ? c[3] : set->values[3];  break;
    case 3:  v = c[1] > set->values[1] ? c[1] : set->values[1];  break;
    case 4:  v = c[2] > set->values[2] ? c[2] : set->values[2];  break;
    case 5:  v = c[4] > set->values[4] ? c[4] : set->values[4];  break;
    case 6:  v = c[9] > set->values[9] ? c[9] : set->values[9];  break;
    case 7:  v = c[10] > set->values[10] ? c[10] : set->values[10]; break;
    case 8:  v = c[11] > set->values[11] ? c[11] : set->values[11]; break;
    case 9:  v = c[12] > set->values[12] ? c[12] : set->values[12]; break;
    case 10: v = c[6] > set->values[6] ? c[6] : set->values[6];  break;
    case 11: v = c[13] > set->values[13] ? c[13] : set->values[13]; break;
    case 12: v = c[14] > set->values[14] ? c[14] : set->values[14]; break;
    case 13: v = c[7] > set->values[7] ? c[7] : set->values[7];  break;
    case 14: v = *(const unsigned *)((const char *)set + 0x200) + g_44D14C + *(const unsigned *)((const char *)&g_raceState.racerPool[0] + 0x1138); break;
    }
    if ((int)v >= (int)g_goalTargets[goal])
        met = true;
    return met;
}

// Index of a track variant (the inlined copy of FindTrackIndex, 0x158640).
static inline int FindVariantIdx(CgsID id)
{
    for (int i = 0; i < kNumTrackVariants; i++) {
        if (g_trackVariants[i] == id)
            return i;
    }
    return -1;
}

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
            if (region == GetTrackRegion(FindVariantIdx(GetEventTrack(id))))
                return true;
        }
    }
    return false;
}

// FUNCTION: 0x0001e4c0 Func_1E4C0
// As Func_1E3D0, but skipping what the profile has marked done (flag=EAX, record=EBX, region on the stack).
extern bool g_44D558[kNumVehicleIds];   // 0x0044D558
extern bool g_44D50F[kNumEvents];       // 0x0044D50F (g_goalDoneCopy+0x14)
bool __stdcall Func_1E4C0(bool flag, SProfileRecord *record, int region)
{
    if (flag) {
        int rank = Func_1E050();
        for (int i = 0; i < kNumVehicleIds; i++) {
            if (Func_1E2B0(record, i, rank) && IsInRegion(i, region) && !g_44D558[i])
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
            if (region == GetTrackRegion(FindVariantIdx(GetEventTrack(id))) && !g_44D50F[i])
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
// esc22: the byte table sends type 11 (not 9) to the counts[4] arm; 5 arms over range 11 -> byte-index table.
// Counts a race event for the local player (this=EAX, event=EDX, flag=BL); counts[14] is the
// field at +0x4C that racestats.h does not declare (the array there stops at counts[13]).
void CRaceStats::Record(const CRaceEvent *event, bool flag)
{
    if (event->racer != g_raceState.racerPool)
        return;
    if (flag)
        counts[10]++;
    else
        counts[9]++;
    const char *e = (const char *)event;
    const char *rs = (const char *)&g_raceState;
    if (e[0x13D9] && *(const char *const *)(e + 0x13E0)) {
        counts[8]++;
        switch (*(const signed char *)(*(const char *const *)(e + 0x13E0) + 0x173)) {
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
    if (e[0x13D8] && !flag)
        counts[5]++;
    if (rs[0x1247])
        counts[7]++;
    if (rs[0x1248] && !flag)
        counts[6]++;
    if (*(const int *)(rs + 0x1354) == 2 || *(const int *)(rs + 0x1368) == 2)
        counts[11]++;
    if (*(const int *)(rs + 0x1354) == 3 || *(const int *)(rs + 0x1368) == 3)
        counts[12]++;
    if (*(const int *)(rs + 0x135C) == 5)
        counts[13]++;
    if (rs[0x1246])
        (&counts[0])[14]++;
}

// FUNCTION: 0x0001e050
// The highest rank among the unlocked vehicles (-1 when none).
int Func_1E050()
{
    int best = -1;
    {
        int i = 0;
        while (i < kNumVehicleIds) {
            if (g_unlocked[i]) {
                if ((g_rankTable[i % 20] + i / 20 * 13) > best) {
                    best = g_rankTable[i % 20] + i / 20 * 13;
                }
            }
            i++;
        }
    }
    {
        return best;
    }
}

struct SVehKeys { char pad00[0x1C]; unsigned flags; char pad20[4]; unsigned char keys[4]; };
// FUNCTION: 0x0001e2b0 Func_1E2B0 (NONMATCHING only block layout and the key loop: the game keeps the flags&1 mismatch `return false` epilogue inline and walks the keys with a pointer plus a -(veh+0x24) offset register (lea eax,[edi+esi]; cmp eax,4); the head up to the flags tests matches; tried: split first ifs (fixed the head), pointer/index/hoisted key loops, merged flags&1 condition, nested body)
bool __stdcall Func_1E2B0(SProfileRecord *profile, int entry, int x)
{
    const signed char *p = (const signed char *)profile;
    if (!g_unlocked[entry])
        return false;
    if (p[0x3CF + entry] > 0)
        return false;
    if (entry / 20 * 13 + g_rankTable[entry % 20] == x)
        return true;
    signed char kind = p[0x497];
    if (kind <= 0)
        return false;
    const SVehKeys *veh = (const SVehKeys *)FindVehicle(entry);
    unsigned flags = veh->flags;
    if (flags & 4) {
        if (kind != 3)
            return false;
        if (p[0x499] == kind)
            return false;
    } else {
        if (p[0x499] > 0)
            return false;
    }
    if (flags & 1) {
        if (p[0x495] != entry - 1)
            return false;
    }
    if (flags & 8) {
        for (const unsigned char *k = veh->keys; k < veh->keys + 4; k++) {
            if (*k != 0xFF) {
                CgsID id = FindVehicleIdByKey(*k);
                if (id != 0) {
                    int idx = FindVehicleIndex(id);
                    if (idx != -1 && idx == p[0x495])
                        return true;
                }
            }
        }
    }
    if (flags & 0x20) {
        if (FindVehicleClass(p[0x495]) == FindVehicleClass(entry))
            return true;
    }
    return false;
}

// FUNCTION: 0x0001d090
// Copies the ten flags at +0x447 to the live table and counts the set ones (record=EAX).
void Profile_1D090(SProfileRecord *record)
{
    const bool *src = (const bool *)record + 0x447;
    g_goalExtraCount = 0;
    for (int i = 0; i < 10; i++) {
        if (src[i])
            g_goalExtraCount++;
        g_goalExtraCopy[i] = src[i];
    }
}

// FUNCTION: 0x0001de50
// Event/goal percentages and counts of the record (record=ESI).
void Profile_1DE50(SProfileRecord *record)
{
    const unsigned *f = (const unsigned *)record;
    if (f[0x200 / 4] == f[0x208 / 4])
        g_profilePctA = 50;
    else
        g_profilePctA = (int)((float)f[0x208 / 4] / (float)(f[0x208 / 4] + f[0x200 / 4]) * g_k3A2928);
    g_44D14C = 0;
    g_44D14C = f[0x154 / 4];
    g_44D14C += f[0x158 / 4];
    g_44D14C += f[0x15C / 4];
    g_44D14C += f[0x160 / 4];
    g_44D14C += f[0x164 / 4];
    g_44D14C += f[0x168 / 4];
    g_44D14C += f[0x16C / 4];
    g_44D14C -= f[0x200 / 4];
    if ((unsigned)g_44D14C == f[0x204 / 4])
        g_profilePctB = 50;
    else
        g_profilePctB = (int)((float)f[0x204 / 4] / (float)(f[0x204 / 4] + g_44D14C) * g_k3A2928);
    g_numGoalsDoneB = 0;
    for (int i = 0; i < 20; i++) {
        if (record->goalDone[i])
            g_numGoalsDoneB++;
    }
}

// ---- p183_prof ----
extern const int g_vehicleCategory[0x43];       // 0x0039FEA8 (frontend/online/screens_C_vt_003ABECC.h)

// FUNCTION: 0x0001b820
// Credit `amount` to a record's per-category / per-track counters, raise its goal counters to the live race stats and (flag) add it
// to the clamped total at +0x200 (amount=EDI, record=ESI).
void __stdcall Profile_1B820(int amount, SProfileRecord *record, CgsID car, CgsID track, bool flag)
{
    char *r = (char *)record;
    int c = FindCarIndex(car);
    if (c != -1)
    {
        int cat = g_vehicleCategory[c];
        ((int *)(r + 0x154))[cat] += amount;
    }
    int t = FindTrackIndex(track);
    if (t != -1)
        *(int *)(r + 0x170 + t * 4) += amount;
    const unsigned *stats = g_raceStats.counts;
    unsigned *goal = (unsigned *)(r + 0x344);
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
    if (flag) {
        int *total = (int *)(r + 0x200);
        *total += amount;
        int v = *total;
        v = Max(v, 0);
        v = Min(v, 1999999999);
        *total = v;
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

// FUNCTION: 0x0001c9d0 Profile_1C9D0 (NONMATCHING register allocation: the game keeps the event index i in EDX (xor edx,edx separate from the zero stores in EAX), the cup in ESI:EBX copied at the inner-loop head and the track search in ECX; here i takes EAX, the cup high half spills to [esp+0x1c] and the search index takes ESI (frame 0x20 vs 0x18); logic is the same; tried: memset vs int loop vs bool loop for the 9 zero stores, inline helpers for member count/member, nested vs continue, explicit break search loop)
// Open the tracks of every unlocked, played event of the record (cups expand to their member events), then count the open tracks.
void __stdcall Profile_1C9D0(SProfileRecord *record)
{
    const SSelectView *r = (const SSelectView *)record;
    memset(g_trackOpen, 0, 9 * 4);
    for (int i = 0; i < kNumEvents; i++) {
        if (!g_eventUnlocked[i] || !g_eventSelectable[i] || r->eventLevel[i] <= 0)
            continue;
        CgsID cup = g_events[i];
        int count = EventMemberCount(cup);
        for (int j = 0; j < count; j++) {
            CgsID event = EventMemberOf(cup, j);
            char name[16];
            CgsIDToString(event, name);
            // "0A0000USC3V1" -> "US_C3_V1"
            name[0] = name[6];
            name[1] = name[7];
            name[2] = '_';
            name[3] = name[8];
            name[4] = name[9];
            name[5] = '_';
            name[6] = name[10];
            name[7] = name[11];
            name[8] = 0;
            int track = FindVariantIdx(CgsIDFromString(name));
            if (track != -1)
                g_trackOpen[track] = true;
        }
    }
    g_trackOpen[4] = true;
    g_trackOpenCount = 0;
    for (int i = 0; i < kNumTrackVariants; i++) {
        if (g_trackOpen[i])
            g_trackOpenCount++;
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
    char *p = (char *)record;
    for (int i = 0; i < 0x49; i++) {
        g_eventUnlocked[i] = 1;
        p[0x386 + i] = 3;
    }
    g_44D15C = 0x49;
    p[0x494] = 0x48;
    for (int i = 0; i < 100; i++) {
        g_unlocked[i] = 1;
        p[0x3CF + i] = 3;
    }
    g_44D160 = 100;
    p[0x495] = 99;
    for (int i = 0; i < NUM_CARS; i++) {
        g_carUnlocked[i] = true;
        record->carOwned[i] = true;
    }
    g_numCarsUnlocked = NUM_CARS;
    for (int i = 0; i < 10; i++)
        p[0x447 + i] = 1;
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
        *(int *)(p + 0x170 + i * 4) = 1000;
        *(float *)(p + 0x20C + i * 4) = g_k3A340C;
        *(float *)(p + 0x2A0 + i * 4) = g_k3A340C;
    }
    for (int i = 0; i < 7; i++)
        *(int *)(p + 0x154 + i * 4) = 1000;
    record->carA = 0;
    record->carB = 0;
    *(int *)(p + 0x200) = 1000;
    *(int *)(p + 0x344) = 1000;
    *(int *)(p + 0x348) = 1000;
    *(int *)(p + 0x34C) = 1000;
    *(int *)(p + 0x350) = 1000;
    *(int *)(p + 0x354) = 1000;
    *(int *)(p + 0x358) = 1000;
    *(int *)(p + 0x35C) = 1000;
    *(int *)(p + 0x360) = 1000;
    *(int *)(p + 0x364) = 1000;
    *(int *)(p + 0x368) = 1000;
    *(int *)(p + 0x36C) = 1000;
    *(int *)(p + 0x370) = 1000;
    *(int *)(p + 0x374) = 1000;
    *(int *)(p + 0x378) = 1000;
    *(int *)(p + 0x37C) = 1000;
    memcpy(g_profileCopyB, g_carUnlocked, 0x58 * 4 + 2);
}

// FUNCTION: 0x0001c1d0
// Start a fresh profile: restore the live block from copy A, mark every event and vehicle level unset and zero the record's
// goals, owned cars, per-track counters and bests, then snapshot the block into copy B (record=EDX).
void Profile_1C1D0(SProfileRecord *record)
{
    SSelectView *r = (SSelectView *)record;
    char *p = (char *)record;
    memcpy(g_carUnlocked, g_profileCopyA, 0x9E * 4);
    for (int i = 0; i < 0x49; i++)
        r->eventLevel[i] = (char)0xFF;
    r->eventIndex = (char)0xFF;
    for (int i = 0; i < 100; i++)
        r->vehicleLevel[i] = (char)0xFF;
    r->vehicleIndex = (char)0xFF;
    for (int i = 0; i < 10; i++)
        p[0x447 + i] = 0;
    for (int i = 0; i < 20; i++)
        record->goalDone[i] = false;
    for (int i = 0; i < 67; i++)
        record->carOwned[i] = false;
    memset(g_savedGoalMet, 0, 20);
    for (int i = 0; i < 36; i++) {
        *(int *)(p + 0x170 + i * 4) = 0;
        *(float *)(p + 0x20C + i * 4) = 0.0f;
        *(float *)(p + 0x2A0 + i * 4) = 0.0f;
    }
    for (int i = 0; i < 7; i++)
        *(int *)(p + 0x154 + i * 4) = 0;
    *(int *)(p + 0x200) = 0;
    *(int *)(p + 0x344) = 0;
    *(int *)(p + 0x348) = 0;
    *(int *)(p + 0x34C) = 0;
    *(int *)(p + 0x350) = 0;
    *(int *)(p + 0x354) = 0;
    *(int *)(p + 0x358) = 0;
    *(int *)(p + 0x35C) = 0;
    *(int *)(p + 0x360) = 0;
    *(int *)(p + 0x364) = 0;
    *(int *)(p + 0x368) = 0;
    *(int *)(p + 0x36C) = 0;
    *(int *)(p + 0x370) = 0;
    *(int *)(p + 0x374) = 0;
    *(int *)(p + 0x378) = 0;
    *(int *)(p + 0x37C) = 0;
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

// FUNCTION: 0x0001af70 (NONMATCHING harness-visible p552 (60 diff lines): the game clears 0x330-0x380 and 0x433-0x451 with unrolled dword stores from one zero register, ours uses memset/rep stos; not tuned (draft from the disassembly, mvploop9))
// Resets a profile record (record=EDX) to a new profile: the default name (text 0xC8, "BURNOUT")
// and the two other default strings (texts 0x1A4 / 0x1A5), all counters and best times cleared,
// the id tables set to -1 and the record marked empty (+0x49B) and +0x49A set.
void Profile_1AF70(SProfileRecord *record)
{
    char *r = (char *)record;
    *(float *)(r + 4) = 0.0f;
    ProfileCopyName((unsigned short *)(r + 0x08), g_textBank->strings[0xC8], 8);
    ProfileCopyName((unsigned short *)(r + 0x1A), g_textBank->strings[0x1A4], 8);
    ProfileCopyName((unsigned short *)(r + 0x2C), g_textBank->strings[0x1A5], 8);
    *(int *)(r + 0x40) = 0;
    *(int *)(r + 0x44) = 0;
    memset(r + 0x48, 0, 0x43 * 4);
    memset(r + 0x154, 0, 0x20C - 0x154);
    for (int i = 0; i < 0x24; i++) {
        ((float *)(r + 0x20C))[i] = 0.0f;
        ((float *)(r + 0x2A0))[i] = 0.0f;
    }
    *(int *)(r + 0x29C) = 0;
    memset(r + 0x330, 0, 0x380 - 0x330);
    memset(r + 0x386, 0xFF, 0x12 * 4 + 1);
    memset(r + 0x3CF, 0xFF, 0x19 * 4);
    memset(r + 0x433, 0, 0x451 - 0x433);
    memset(r + 0x451, 0, 0x10 * 4 + 3);
    r[0x384] = 0;
    *(int *)(r + 0x380) = -1;
    r[0x49B] = 1;
    memset(r + 0x494, 0xFF, 6);
    r[0x49A] = 1;
}

extern const CgsID g_carUnlockEvents[]; // 0x003A0620 the event that unlocks a car, by rank
extern int  g_fe_44D14C;                // 0x0044D14C
extern int  g_fe_44D1BC;                // 0x0044D1BC
extern int  g_fe_44D158;                // 0x0044D158
extern int  g_fe_44D168;                // 0x0044D168
extern int  g_fe_44D1D0;                // 0x0044D1D0
extern int  g_fe_44D1F8;                // 0x0044D1F8
extern int  g_fe_44D220;                // 0x0044D220
extern char g_fe_44D00B[20];            // 0x0044D00B
extern char g_fe_44D0FA[10];            // 0x0044D0FA

// The unlock argument of car `car`: the event index for kinds 1/2, else its g_carRank value (0 for no car).
static inline unsigned CarUnlockArg(int car)
{
    if (car == -1 || car >= NUM_CARS)
        return 0;
    int kind = g_carClass[car];
    if (kind == 2 || kind == 1)
        return FindEvent(g_carUnlockEvents[g_carRank[car]]);
    return g_carRank[car];
}

// The unlock kind of car `car` (0 = always earned, also for no car).
static inline unsigned CarUnlockKind(int car)
{
    if (car == -1 || car >= NUM_CARS)
        return 0;
    return g_carClass[car];
}

// FUNCTION: 0x0001cbc0 IsCarEarned (NONMATCHING, see below)
// NONMATCHING: the game keeps a bool result in AL (`xor al,al` before the kind switch), the argument
// in ECX and the constant 3 in BL (ebx pushed at the switch); ours keeps the argument in EAX and
// returns per case. Every `earned`-variable form tried (match_m7: 10 variants) moved `record` to a
// direct EDI param and cost UpdateUnlockedCars 0x1CE70 and ApplyProfile 0x1BE60 their match.
// Whether car `car` (0..66) is earned under `record`: by its unlock kind g_carClass[car] (0 = always,
// 1 = its event unlocked, 2 = its event won (result 3), 3 = a whole series won, 4/5/10 = counters, ...).
bool IsCarEarned(const SProfileRecord *record, int car)
{
    const unsigned char *r = (const unsigned char *)record;
    unsigned arg = CarUnlockArg(car);
    int i;
    switch (CarUnlockKind(car)) {
    case 0:
        return true;
    case 2:
        if (r[0x386 + arg] != 3)
            return false;
    case 1:
        return g_eventUnlocked[arg] != 0;
    case 3: {
        int lo, hi;
        switch (arg) {
        case 1: lo = 0x0B; hi = 0x17; break;
        case 2: lo = 0x18; hi = 0x25; break;
        case 3: lo = 0x26; hi = 0x36; break;
        case 4: lo = 0x37; hi = 0x48; break;
        default: lo = 0; hi = 10; break;
        }
        for (i = lo; i <= hi; i++)
            if (r[0x386 + i] != 3)
                return false;
        return true;
    }
    case 4:
        return arg <= *(const unsigned *)(r + 0x40);
    case 5:
        return arg <= (unsigned)(*(const int *)(r + 0x200) + g_fe_44D14C);
    case 6:
        return (int)arg <= g_fe_44D220 + g_fe_44D1F8 + g_fe_44D1D0;
    case 7:
        for (i = 0; i <= 0x48; i++)
            if (r[0x386 + i] != 3)
                return false;
        return true;
    case 8:
        for (i = 0; i <= 99; i++)
            if (r[0x3CF + i] != 3)
                return false;
        return true;
    case 9:
        return g_fe_44D1BC > 0xAC;
    case 10:
        return arg <= *(const unsigned *)(r + 0x44);
    case 0xB:
        for (i = 0; i < 20; i++)
            if (r[0x433 + i] == 0)
                return false;
        return true;
    case 0xC:   // false either way below 20 (the game's own code)
        if (g_fe_44D158 > 0x13)
            return true;
        for (i = 0; i < 20; i++)
            if (g_fe_44D00B[i] == 0)
                return false;
        return false;
    case 0xD:
        if (g_fe_44D168 > 9)
            return true;
        for (i = 0; i < 10; i++)
            if (g_fe_44D0FA[i] == 0)
                return false;
        return false;
    case 0xE:
        for (i = 0; i < 10; i++)
            if (r[0x447 + i] == 0)
                return false;
        return true;
    }
    return false;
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

struct SRegionCount { int byLevel[4]; int total; };     // 0x14: entries by best level 1..3, all entries
extern SRegionCount g_regionCounts[4];  // 0x0044D16C
extern SRegionCount g_regionSplit[6];   // 0x0044D1C4
extern int  g_44D1BC;                   // 0x0044D1BC
extern int  g_44D1C0;                   // 0x0044D1C0
extern int  g_44D168;                   // 0x0044D168
extern int  g_44D15C;                   // 0x0044D15C
extern int  g_44D160;                   // 0x0044D160
extern bool g_44D0F0[10];               // 0x0044D0F0
extern bool g_44D0FA[10];               // 0x0044D0FA
extern float g_44D134;                  // 0x0044D134
extern float g_44D13C;                  // 0x0044D13C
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
static inline int TrackVariantSlot(CgsID id)
{
    for (int i = 0; i < kNumTrackVariants; i++)
        if (g_trackVariants[i] == id)
            return i;
    return -1;
}
static inline bool UnlockPlayed(char level, unsigned flags)
{
    return (flags & 4) ? level == 3 : level > 0;
}
// Flag 8: the entries named by the keys played (all of them, or any with flag 0x10).
static bool UnlockByKeys(const SSelectView *r, const SUnlockEntry *e)
{
    unsigned flags = e->flags;
    bool any = (flags & 0x10) != 0;
    for (int k = 0; k < 4; k++) {
        if (e->keys[k] == 0xFF)
            continue;
        CgsID id = FindVehicleIdByKey(e->keys[k]);
        if (id == 0) {
            if (any)
                return true;
            continue;
        }
        char level = 0;
        int ev = FindEvent(id);
        if (ev == -1) {
            int v = VehicleSlot(id);
            if (v != -1)
                level = r->vehicleLevel[v];
        } else {
            level = r->eventLevel[ev];
        }
        bool played = UnlockPlayed(level, flags);
        if (any) {
            if (played)
                return true;
        } else if (!played) {
            return false;
        }
    }
    return !any;
}

// FUNCTION: 0x0001c340 (NONMATCHING draft from the disassembly, mvploop12)
// Which events (g_eventUnlocked) and vehicles (g_unlocked) a record has unlocked, from the
// unlock rules of the vehicle database's entries.
void __stdcall Profile_1C340(SProfileRecord *record)
{
    SSelectView *r = (SSelectView *)record;
    unsigned played = *(unsigned *)((char *)record + 0x40);
    memset(g_eventUnlocked, 0, kNumEvents);
    memset(g_unlocked, 0, kNumUnlockables);
    g_44D15C = 0;
    g_44D160 = 0;
    for (int g = 0; g < g_vehicleDb->numGroups; g++) {
        CVehicleGroup *group = &g_vehicleDb->groups[g];
        for (int c = 0; c < group->numClasses; c++) {
            CVehicleClass *cls = &group->classes[c];
            SUnlockEntry *entries = (SUnlockEntry *)cls->vehicles;
            for (int i = 0; i < cls->numVehicles; i++) {
                SUnlockEntry *e = &entries[i];
                int ev = FindEvent(e->info->id);
                if (ev == -1)
                    continue;
                if (e->flags & 0x1C00)
                    r->eventLevel[ev] = 3;
                if (e->flags == 0)
                    g_eventUnlocked[ev] = 1;
                if (e->flags & 1) {
                    if (ev == 0)
                        g_eventUnlocked[0] = 1;
                    else if (r->eventLevel[ev - 1] > 0)
                        g_eventUnlocked[ev] = 1;
                }
                if ((e->flags & 2) && played >= e->need)
                    g_eventUnlocked[ev] = 1;
                if (e->flags & 8)
                    g_eventUnlocked[ev] = UnlockByKeys(r, e);
                unsigned flags = e->flags;
                if (flags & 0x20) {
                    bool result = true;
                    for (int j = 0; j < i; j++) {
                        int ev2 = FindEvent(entries[j].info->id);
                        if (ev2 == -1)
                            continue;
                        char level = r->eventLevel[ev2];
                        if ((flags & 4) ? level != 3 : level > 0) {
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
    }
    for (int g = 0; g < g_vehicleDb->numGroups; g++) {
        CVehicleGroup *group = &g_vehicleDb->groups[g];
        for (int c = 0; c < group->numClasses; c++) {
            CVehicleClass *cls = &group->classes[c];
            SUnlockEntry *entries = (SUnlockEntry *)cls->vehicles;
            for (int i = 0; i < cls->numVehicles; i++) {
                SUnlockEntry *e = &entries[i];
                int v = VehicleSlot(e->info->id);
                if (v == -1)
                    continue;
                if (e->flags & 0x1C00)
                    r->vehicleLevel[v] = 3;
                if (e->flags == 0)
                    g_unlocked[v] = 1;
                if (e->flags & 1) {
                    if (v == 0)
                        g_unlocked[0] = 1;
                    else if (r->vehicleLevel[v - 1] > 0 && g_unlocked[v - 1])
                        g_unlocked[v] = 1;
                }
                if ((e->flags & 2) && played >= e->need)
                    g_unlocked[v] = 1;
                if (e->flags & 8)
                    g_unlocked[v] = UnlockByKeys(r, e);
                unsigned flags = e->flags;
                if (flags & 0x20) {
                    bool result = true;
                    for (int j = 0; j < i; j++) {
                        int v2 = VehicleSlot(entries[j].info->id);
                        if (v2 == -1)
                            continue;
                        char level = r->vehicleLevel[v2];
                        if ((flags & 4) ? level != 3 : level > 0) {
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

// The region of a track variant from its id's first letter: U 0, E 1, A 2, else 3.
static int TrackRegion(CgsID track)
{
    char buf[16];
    CgsIDToString(track, buf);
    if (buf[0] == 0x41)                 // A
        return 2;
    if (buf[0] == 0x45)                 // E
        return 1;
    return buf[0] == 0x55 ? 0 : 3;      // U
}
static void CountLevel(int region, int kind, int level)
{
    g_regionCounts[region].byLevel[level]++;
    g_regionCounts[3].byLevel[level]++;
    g_regionCounts[3].total++;
    g_44D1C0++;
    g_regionSplit[region * 2 + kind].byLevel[level]++;
}

// FUNCTION: 0x0001d4c0 (NONMATCHING draft from the disassembly, mvploop12)
// Per-region counts of the events and vehicles (by best level), and the special-event flags.
void __stdcall Profile_1D4C0(SProfileRecord *record)
{
    SSelectView *r = (SSelectView *)record;
    memset(g_regionCounts, 0, sizeof(SRegionCount) * 4);
    memset(g_regionSplit, 0, sizeof(SRegionCount) * 6);
    g_44D1C0 = 0;
    g_44D168 = 0;
    for (int g = 0; g < g_vehicleDb->numGroups; g++) {
        CVehicleGroup *group = &g_vehicleDb->groups[g];
        for (int c = 0; c < group->numClasses; c++) {
            CVehicleClass *cls = &group->classes[c];
            SUnlockEntry *entries = (SUnlockEntry *)cls->vehicles;
            for (int i = 0; i < cls->numVehicles; i++) {
                const SUnlockInfo *info = (const SUnlockInfo *)entries[i].info;
                int ev = FindEvent(info->id);
                if (ev == -1)
                    continue;
                int t = TrackVariantSlot(info->track);
                if (t == -1)
                    continue;
                int region = TrackRegion(g_trackVariants[t]);
                if (region < 3) {
                    g_regionSplit[region * 2].total++;
                    g_regionCounts[region].total++;
                }
                if (!g_eventUnlocked[ev])
                    continue;
                int k;
                for (k = 0; k < NUM_SPECIAL_EVENTS; k++)
                    if (FindEvent(g_specialEvents[k]) == ev) {
                        g_44D0F0[k] = 1;
                        break;
                    }
                int level = r->eventLevel[ev];
                if (level <= 0 || region > 2)
                    continue;
                CountLevel(region, 0, level);
                if (level == 3) {
                    g_44D1BC++;
                    for (k = 0; k < NUM_SPECIAL_EVENTS; k++)
                        if (FindEvent(g_specialEvents[k]) == ev) {
                            g_44D0FA[k] = 1;
                            g_44D168++;
                            break;
                        }
                }
            }
        }
    }
    for (int g = 0; g < g_vehicleDb->numGroups; g++) {
        CVehicleGroup *group = &g_vehicleDb->groups[g];
        for (int c = 0; c < group->numClasses; c++) {
            CVehicleClass *cls = &group->classes[c];
            SUnlockEntry *entries = (SUnlockEntry *)cls->vehicles;
            for (int i = 0; i < cls->numVehicles; i++) {
                const SUnlockInfo *info = (const SUnlockInfo *)entries[i].info;
                int v = VehicleSlot(info->id);
                if (v == -1)
                    continue;
                int t = TrackVariantSlot(info->track);
                if (t == -1)
                    continue;
                int region = TrackRegion(g_trackVariants[t]);
                if (region < 3) {
                    g_regionSplit[region * 2 + 1].total++;
                    g_regionCounts[region].total++;
                }
                if (!g_unlocked[v])
                    continue;
                int level = r->vehicleLevel[v];
                if (level < 1 || region > 2)
                    continue;
                CountLevel(region, 1, level);
                if (level == 3)
                    g_44D1BC++;
            }
        }
    }
}

extern float g_44D134;                 // 0x0044D134 best A value (g_profileTrackA's)
extern float g_44D13C;                  // 0x0044D13C best B value (g_profileTrackB's)

// FUNCTION: 0x0001dbb0
// The most used car (record+0x48 counts) and the best A/B values over the track variants.
// record=ESI.
void Profile_1DBB0(SProfileRecord *record)
{
    unsigned most = 0;
    g_profileCar = -1;
    int i = 0;
    const unsigned *uses = (const unsigned *)((const char *)record + 0x48);
    for (; i < 0x43; i++, uses++)
        if (most < *uses) {
            g_profileCar = i;
            most = *uses;
        }
    const SBestViewA *a = (const SBestViewA *)record;
    const SBestViewB *b = (const SBestViewB *)record;
    g_profileTrackA = -1;
    g_44D134 = 0.0f;
    g_profileTrackB = -1;
    g_44D13C = 0.0f;
    for (int i = 0; i < kNumTrackVariants; i++) {
        if (a->best[i] > g_44D134) {
            g_44D134 = a->best[i];
            g_profileTrackA = i;
        }
        if (b->best[i] > g_44D13C) {
            g_44D13C = b->best[i];
            g_profileTrackB = i;
        }
    }
}
