// Harness driver for src/frontend/widgets/widgets_004.cpp (0xE21D0 PrevEntry).
#define FE_WIDGETMGR
#include "widget_standins.h"
#include "assets/events.h"
#include "assets/vehicledb.h"
#include "frontend/randomunlock.h"
// IsOnCourse / IsEventOnCourse stand-ins, g_unlocked / g_eventUnlocked, g_trackVariants storage
// and the real CgsIDToString (shared with CB3SatNavComponent's 0xD80E0 case).
#include "C_vt_003AB4D0.d80e0.cpp"
#include "assets011_syms.h"
CVehicleDb *g_vehicleDb;                // 0x004D1FE8 (the d80e0 stand-ins read it since esc250)

const CgsID g_events[kNumEvents] = { 1 };
const CgsID g_ev0[2] = { 5, 6 };
const CgsID *const g_eventGroups[kNumEventGroups] = { g_ev0, g_ev0, g_ev0, g_ev0, g_ev0, g_ev0, g_ev0 };
const CgsID g_vehicleIds[kNumVehicleIds] = { 2 };

extern "C" __declspec(dllexport) int HarnessEntry()
{
    CB3SatNavComponent *w = &g_widgetMgr.m_w0070;
    if (w->PrevEntry())             // 0x7525F: push 0x54FFA0; call; test al,al
        g_feClob();
    return 0;
}
