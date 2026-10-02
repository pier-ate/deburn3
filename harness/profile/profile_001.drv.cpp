// Harness driver for src/profile/profile_001.cpp.
#include "game/savegame.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp)();
volatile int g_sink;

CgsID SelectedTrackA();
CgsID CarAOf(const SProfileRecord *record);
CgsID SelectedTrackB();
CgsID CarBOf(const SProfileRecord *record);
void MarkGoals(SProfileRecord *record, const unsigned *mask);
bool __stdcall IsTrackOpen(CgsID id);
CgsID ProfileCar();
void UpdateUnlockedCars(const SProfileRecord *record);
void UpdateGoals(const SProfileRecord *record);

int  g_profileCar, g_profileTrackA, g_profileTrackB;
bool g_trackOpen[64];
bool g_carUnlocked[NUM_CARS];
int  g_numCarsUnlocked;
bool g_goalDone[20];
int  g_numGoalsDone;
extern const CgsID g_carIds[NUM_CARS] = { 1 };
extern const CgsID g_trackVariants[NUM_TRACKS] = { 2 };
struct CTrackList { int Find(CgsID id); };
CTrackList g_trackList;
int CTrackList::Find(CgsID id)
{
    CONV_STACK(id);
    g_fp();
    return (int)id;
}
typedef int (CTrackList::*PFN_Find)(CgsID);
PIN_METHOD(CTrackList, Find, PFN_Find);
int FindTrackIndex(CgsID id) { g_fp(); return (int)id; }
PIN_FUNC(FindTrackIndex);
// 0x1CBC0 (car=EAX, record=ECX), 0x1D1D0 (record=EDX, goal=EDI)
bool IsCarEarned(const SProfileRecord *record, int car)
{
    g_sink = car;
    g_sink = record->carA;
    g_fp();
    return g_sink != 0;
}
void __fastcall Touch(int a, const SProfileRecord *b) { g_sink = a + b->carA; g_fp(); }
PIN_FUNC(Touch);
volatile int g_s3;
bool IsGoalDone(const SProfileRecord *record, int goal)
{
    int x = g_s3;
    Touch(x, record);
    g_sink = goal + x;
    g_s3 = goal;
    return g_sink != 0;
}

SProfileRecord g_rec;
unsigned g_mask[0x40];
SProfileRecord *g_goalSetRec;
volatile CgsID g_out;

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
}
