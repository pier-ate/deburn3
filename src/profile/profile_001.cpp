// Profile progress tables (config/tu_split.csv tu 19, 0x1AF30-0x1E5F0, .CRT$XCU segment 13).
// 0x1AF30 and 0x1AF40 (FloorF) at the head are header-inline copies, not this module's code.
// Only the small accessors are decompiled so far. Placeholder names.
#include "game/savegame.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"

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
int FindTrackIndex(CgsID id);                                   // 0x158640 (cdecl)
bool IsCarEarned(const SProfileRecord *record, int car);        // 0x1CBC0 (car=EAX, record=ECX)
bool IsGoalDone(const SProfileRecord *record, int goal);        // 0x1D1D0 (record=EDX, goal=EDI)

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
void Profile_1B3A0(bool *list);                     // 0x1B3A0 (list=EDX)
void Profile_1BBE0(SProfileRecord *record);         // 0x1BBE0 (record=EAX)
void __stdcall Profile_1C340(SProfileRecord *record);
void __stdcall Profile_1D4C0(SProfileRecord *record);
void Profile_1DBB0(SProfileRecord *record);         // record=ESI
void Profile_1DE50(SProfileRecord *record);         // record=ESI
void Profile_1D090(SProfileRecord *record);         // record=EAX
void __stdcall Profile_1C9D0(SProfileRecord *record);
void Profile_1CED0();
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
    Profile_1CED0();
    Profile_1CF50(record);
    float n = MaxF((float)(g_numCarsUnlocked + g_profileCount1B8 - 3), 0.0f);
    float p = (float)pow(2.0, (double)(n * 0.00421941f));
    g_profileScore = (int)Floor(p * 100.0f - 100.0f + 0.5f);
    int score = MaxI(g_profileScore, 0);
    g_profileScore = MinI(score, 100);
}
