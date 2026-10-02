// Front-end screen C_vt_003AC00C (g_screenMgr+0xC14) activation (config/tu_split.csv tu 186,
// 0x73AE0-0x73B9E, .CRT$XCU segment 179: headers H1 H2 H3 H5 H4 H6). The screen's update
// (0x73BA0) follows in C_vt_003AC00C.cpp.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/femode.h"
#include "frontend/screenext.h"
#include "assets/vehicledb.h"

// FUNCTION: 0x00073ae0
// NONMATCHING: the game builds an 8-aligned EBP frame (`and esp,-8`, as do the activations 0x7E960, 0xA66A0, 0x85170 and 0x85440) and saves EDI in the prologue; the source of the alignment is unknown. Everything else matches.
// Called by state C_vt_003AC1B8's neighbour 0x66C00 on enter: shows the current vehicle's name.
bool __stdcall ActivateScreen_003AC00C(C_vt_003AC00C *screen)
{
    CLink *link = g_race.current;
    link->mode->Slot13();
    SetCurrentScreen(screen);

    int index = FindVehicleIndex(FeLinkVehicleId(link));
    int text;
    if (index >= 0)
        text = index + 0x549;
    else
        text = 0x47B;
    g_widgetMgr.m_w0A98.SetText(5, g_textBank->strings[text]);
    g_widgetMgr.m_w0D80.Func_D4700(0x10, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}
