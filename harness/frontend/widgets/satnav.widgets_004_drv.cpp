// Harness driver for src/frontend/widgets/widgets_004.cpp (0xE21D0 PrevEntry).
#include "widget_standins.h"
#include "assets/events.h"
#include "assets/progressiondata.h"
#include "frontend/randomunlock.h"
// IsOnCourse / IsEventOnCourse stand-ins, g_unlocked / g_eventUnlocked, g_trackVariants storage
// and the real CgsIDToString (shared with CB3SatNavComponent's 0xD80E0 case).
// Stand-ins for src/frontend/widgets/satnav.cpp 0xD80E0 (p384_fron): IsOnCourse (region=EAX, entry=ECX,
// course on the stack), FindCrashEventChallenge, the real events.cpp and the const tables the loops read (raw storage keeps the loads).
#include "frontend/satnav.h"
#include "assets/progressiondata.h"
#include "assets/events.h"
#include "frontend/randomunlock.h"
#include "common/pin.h"
#include "core/conv.h"

static void (*volatile g_d80Clob)();
static volatile int g_d80Sink[8];
extern "C" unsigned __int64 g_trackVariantsStorage[40];
extern unsigned __int64 g_trackVariantsStorage[40];
#pragma comment(linker, "/alternatename:?g_trackVariants@@3QB_KB=_g_trackVariantsStorage")
extern void *volatile g_d80EscTv[];

static void __fastcall D80Sink(int a, int b) { g_d80Sink[0] = a + b; }
extern const int g_eventGroupSizes[kNumEventGroups];
extern const int g_eventKinds[kNumEvents];
// c1x: nothing is renamed any more: GetRegionCourseStatus, GetEventTrack, GetEventCourse, EventKindText and GetEventMember are the real
// bodies too, their stand-ins are gone. 0xD8530 37 -> 47: the same instructions as in the whole-program link.

const CgsID g_events[kNumEvents] = { 1 };
const CgsID g_ev0[2] = { 5, 6 };
const CgsID *g_eventGroups[kNumEventGroups] = { g_ev0, g_ev0, g_ev0, g_ev0, g_ev0, g_ev0, g_ev0 };
const CgsID g_crashEventIds[kNumCrashEventIds] = { 2 };

extern "C" __declspec(dllexport) int HarnessEntry_widgets_004()
{
    CB3SatNavComponent *w = &g_widgetMgr.m_satNav;
    if (w->PrevEntry())             // 0x7525F: push 0x54FFA0; call; test al,al
        g_feClob();
    return 0;
}
