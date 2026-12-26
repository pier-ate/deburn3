// Front-end screen C_vt_003AC00C (g_screenMgr+0xC14) activation (config/tu_split.csv tu 186,
// 0x73AE0-0x73B9E, .CRT$XCU segment 179: headers H1 H2 H3 H5 H4 H6). The screen's update
// (0x73BA0) follows in C_vt_003AC00C.cpp.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/oldnames.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 194 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants194(float r) { return r * krPopupWidth; }
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/femode.h"
#include "assets/vehicledb.h"
#include "core/conv.h"
#include "frontend/fescreen.h"

// FUNCTION: 0x00073ae0
// (esc5) The `and esp,-8` frame is the R7b provider frame: this function and three of its callees (SetText,
// Func_D4700, Refresh) need an 8-aligned stack, four in all, so it realigns once for them. Its own need is an
// 8-byte-aligned temporary the optimiser deleted (CONV_ALIGN_NEED); the CgsID from VehicleId() is a candidate.
// Called by state C_vt_003AC1B8's neighbour 0x66C00 on enter: shows the current vehicle's name.
bool C_vt_003AC00C::Activate()
{
    CONV_ALIGN_NEED();
    CLink *link = g_game.current;
    link->mode->Slot13();
    SetCurrentScreen(this);

    int index = FindVehicleIndex(link->VehicleId());
    int text;
    if (index >= 0)
        text = index + 0x549;
    else
        text = 0x47B;
    g_widgetMgr.m_w0A98.SetText(5, g_textBank->strings[text]);
    g_widgetMgr.m_w0D80.Func_D4700(0x10, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

// ---- C_vt_003AC00C.cpp until q2x (tools/filemerge.py) ----
// FUNCTION: 0x00073ba0
// Waits for player 0 to confirm, or player 1 while the special event link is the current one.
void C_vt_003AC00C::Slot0()
{
    if (g_feFade.m_phase == 5 &&
        (g_game.input.MenuAccept(0) ||
         (g_game.input.MenuAccept(1) && g_game.current && g_game.current == &g_special)))
        BeginScreenExit(true);
}
