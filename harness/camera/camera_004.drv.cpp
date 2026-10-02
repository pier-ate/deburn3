// Harness driver for src/camera/camera_004.cpp.
#include "cg1/cgsid.h"
#include "frontend/randomunlock.h"
#include "camera/tracktables.h"

const CgsID  g_events[kNumEvents] = { 9, 10 };
static const CgsID s_group0[] = { 11 };
const CgsID *const g_eventGroups[kNumEventGroups] = { s_group0 };
char         g_eventUnlocked[kNumEvents];
char         g_unlocked[kNumUnlockables];
const CgsID  g_unlockableIds[kNumUnlockables] = { 12 };
void *volatile harness_escape[] = { g_eventUnlocked, g_unlocked };

// 0x1582D0: cdecl, id on the stack.
static void (*volatile g_fp)();
CgsID GetEventTrack(CgsID event)
{
    g_fp();
    return event + 1;
}

int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry(int region)
{
    if (IsRegionAvailable(region))      // 0x74AF4: push region; call; test al,al
        g_sink++;
}
