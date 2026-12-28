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
unsigned __int64 g_trackVariantsStorage[40] = { 1, 2 };
#pragma comment(linker, "/alternatename:?g_trackVariants@@3QB_KB=_g_trackVariantsStorage")
void *volatile g_d80EscTv[] = { g_trackVariantsStorage };

static void __fastcall D80Sink(int a, int b) { g_d80Sink[0] = a + b; }
PIN_FUNC(D80Sink);
bool IsOnCourse(int region, int entry, int course)
{
    CONV_STACK(course);
    g_d80Sink[1] = region;
    g_d80Sink[2] = entry;
    g_d80Sink[7] = course;
    g_d80Clob();
    return g_d80Sink[3] != 0;
}
CChallengeInfo *FindCrashEventChallenge(int index)
{
    CONV_STACK(index);
    g_d80Sink[5] = index;
    g_d80Clob();
    return (CChallengeInfo *)g_d80Sink[6];
}
PIN_FUNC(FindCrashEventChallenge);
// h12w: the real events.cpp for IsEventOnCourse 0x158080, GetEventType 0x158340 and FindEventChallenge 0x157ED0.
// None of them writes memory in the game, so 0xD6D20 keeps numGroups in a stack slot over its event loop and
// XMM registers over the calls (esc250); the old opaque stand-ins hid both. (widgets_004 / widgets_005 include this file too.)
extern const int g_eventGroupSizes[kNumEventGroups] = { 3, 2 };    // 0x0039E778 (.rdata)
extern const int g_eventKinds[kNumEvents] = { 2, 1 };              // 0x0039E180 (.rdata)
// c1x: nothing is renamed any more: GetRegionCourseStatus, GetEventTrack, GetEventCourse, EventKindText and GetEventMember are the real
// bodies too, their stand-ins are gone. 0xD8530 37 -> 47: the same instructions as in the whole-program link.
#include "../../../src/assets/events.cpp"
#include "../../../src/cg1/valuedb/cgsid.cpp"         // CgsIDToString 0x1AECC0 (the real body)
