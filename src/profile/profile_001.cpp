// Profile progress tables (config/tu_split.csv tu 19, 0x1AF30-0x1E5F0, .CRT$XCU segment 13).
// 0x1AF30 and 0x1AF40 (FloorF) at the head are header-inline copies, not this module's code.
// Only the small accessors are decompiled so far. Placeholder names.
#include <xtl.h>
#include "game/savegame.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"
#include "assets/events.h"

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
void Profile_1B2B0(bool *dst);                      // 0x1B2B0 (dst=EDX)
extern bool g_profileCopyA[0x9E * 4];               // 0x0044D240
extern bool g_profileCopyB[0x58 * 4 + 2];           // 0x0044D4B8
extern int  g_profileResets;                        // 0x0044CFC0 (g_goalSet+4)
extern bool g_cupDone[5];                           // 0x0044D122 (indexed by cup type 1..4)
extern const int g_goalCarTable[20];                // 0x0039FB00
void Profile_1B3A0(bool *list);                     // 0x1B3A0 (list=EDX)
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

// FUNCTION: 0x0001b5c0 (NONMATCHING only the missing `mov al,1` return: the original returns true in AL (callers ignore it) but savegame.h declares ResetProfile void, and the return type is part of the mangled name; fix = declare it bool in savegame.h and its stand-ins, merge item)
// Reset a profile record and the live tables derived from it (record=EBX; callers keep it there).
void ResetProfile(SProfileRecord *record)
{
    Profile_1AF70(record);
    memset(g_raceStats.goalMet, 0, 20);
    Profile_1B3A0(g_carUnlocked);
    Profile_1B2B0(g_profileCopyB);
    memcpy(g_profileCopyA, g_carUnlocked, 0x9E * 4);
    ApplyProfile(record);
    g_profileResets++;
    memcpy(g_profileCopyB, g_carUnlocked, 0x58 * 4 + 2);
}

struct SClampView { char pad[0x40]; int value; };    // +0x40 of the block 0x1B6F0 works on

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

// FUNCTION: 0x0001ba00 (NONMATCHING only the prologue/epilogue push order: original pushes ESI then EBX, here EBX then ESI; tried: loop forms, compare order, int i hoisting, inline vs forceinline)
void SProfileRecord::RecordBestA(float value, CgsID car, CgsID track)
{
    SBestViewA *view = (SBestViewA *)this;
    int t = FindTrackIndex(track);
    if (value > view->best[t]) {
        int i = 0;
        const float *p = view->best;
        for (; i < kNumTrackVariants; i++, p++) {
            if (*p >= value) {
                view->best[t] = value;
                return;
            }
        }
        int c = FindCarIdx(car);
        if (c != -1)
            carA = c;
        view->best[t] = value;
    }
}

// FUNCTION: 0x0001baf0 (NONMATCHING only the prologue/epilogue push order: original pushes ESI then EBX, here EBX then ESI; same as 0x1BA00)
void SProfileRecord::RecordBestB(float value, CgsID car, CgsID track)
{
    SBestViewB *view = (SBestViewB *)this;
    int t = FindTrackIndex(track);
    if (value > view->best[t]) {
        int i = 0;
        const float *p = view->best;
        for (; i < kNumTrackVariants; i++, p++) {
            if (*p >= value) {
                view->best[t] = value;
                return;
            }
        }
        int c = FindCarIdx(car);
        if (c != -1)
            carB = c;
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

// FUNCTION: 0x0001d490  (NONMATCHING: the IsGoalDone stand-in (record=EDX kept live, goal=EDI, a leaf) is not reproduced; the body is the same)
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

// Min/Max from core/maths.h as __forceinline: ApplyProfile expands both after Floor/MaxF.
static __forceinline int MaxI(int a, int b)
{
    int r;
    __asm {
        movd    mm0, b
        movd    mm1, b
        pcmpgtd mm0, a
        pand    mm1, mm0
        pandn   mm0, a
        por     mm0, mm1
        movd    r, mm0
        emms
    }
    return r;
}
static __forceinline int MinI(int a, int b)
{
    int r;
    __asm {
        movd    mm0, a
        movd    mm1, b
        pcmpgtd mm0, mm1
        pand    mm1, mm0
        pandn   mm0, a
        por     mm0, mm1
        movd    r, mm0
        emms
    }
    return r;
}

// FUNCTION: 0x0001be60 (NONMATCHING only the UpdateGoals call: the game passes record in EDX (0x1D1D0 IsGoalDone is a real leaf reading [edx+0x344..], not decompiled); the rest lines up; tried: forceinline Min/Max, MaxF operand order, pinned stdcall stand-ins)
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
    float n = MaxF((float)(g_numCarsUnlocked + g_profileCount1B8 - 3), 0.0f);
    float p = (float)pow(2.0, (double)(n * 0.00421941f));
    g_profileScore = (int)Floor(p * 100.0f - 100.0f + 0.5f);
    int score = MaxI(g_profileScore, 0);
    g_profileScore = MinI(score, 100);
}

// Profile helpers with custom conventions (placeholder names).
int Func_1E050();                                       // 0x1E050
// 0x1E3D0 (not decompiled): flag=EAX, record=EBX, skip=EDI, slot on the stack, ret 4.
struct CSlotCheck { bool Check(int slot, bool flag, int skip, SProfileRecord *record); };
extern CSlotCheck g_slotCheck;

// FUNCTION: 0x0001e180
int __stdcall Func_1E180(int unused)
{
    return Func_1E050() / 13;
}

// FUNCTION: 0x0001e5c0 (NONMATCHING only the 0x1E3D0 stand-in convention (flag=EAX, record=EBX, skip=EDI, ret 4) is not reproduced, so record/skip land in other registers; tried: member this stand-in, dummy-class member, local/param use counts, param order)
// Is any slot other than `skip` usable (placeholder reading).
bool Func_1E5C0(SProfileRecord *record, int skip)
{
    for (int i = 0; i < 3; i++) {
        if (i != skip && g_slotCheck.Check(i, !record->m_49A, skip, record))
            return true;
    }
    return false;
}
