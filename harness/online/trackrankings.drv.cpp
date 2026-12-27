// Harness driver for src/online/trackrankings.cpp.
#include "frontend/onlineflowscreens.h"
#include "frontend/widgetmgr.h"
#include "assets/events.h"
#include "common/pin.h"
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../frontend/fe_standins.h"
#define ONL_WIDGETS
#define ONL_SETUP_F0EA0
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "../frontend/online/online_standins.h"

extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")

static volatile int g_trkSink[64];
const int g_trackVariantNameIds[kNumTrackVariants] = { 1 };
// 0x158640 FindTrackIndex (cdecl, id on the stack).
int FindTrackIndex(CgsID id)
{
    for (int i = 0; i < g_trkSink[0]; i++)
        if (((volatile CgsID *)g_trkSink)[i] == id)
            return i;
    return -1;
}
PIN_FUNC(FindTrackIndex);

void CB3OnlineTrackRecordsMenuPage::Update() { g_onlSink[20] = ((CB3OnlineCrashRecordsMenuPage *)this)->m_list.pos; }
void CB3OnlineTrackRecordsMenuPage::Release() {}
CB3OnlineTrackRecordsMenuPage g_screen6E20;
CgsID g_onlVehicle[2];

// 0x6F49A: this in EAX, the vehicle id pushed, then `mov al,1`.
extern "C" __declspec(dllexport) bool HarnessEntry(int n)
{
    g_screen6E20.Open(g_onlVehicle[n]);
    if (n > 5)
        g_screen6E20.Open(g_onlVehicle[1]);
    return true;
}
