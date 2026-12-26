// Activation of the online menu screen C_vt_003AC084 (config/tu_split.csv tu 249,
// 0x967D0-0x968ED, .CRT$XCU segment 238: headers H1 H2 H3 H5 H4 H6 H7).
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
#include "core/consts/highlightfade.h"
#include "core/consts/oldnames.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 251 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants251(float r) { return r * krPopupWidth; }
#include "frontend/online/onlinescreens.h"
#include "frontend/widgetmgr.h"
#include "assets/vehicledb.h"
#include "core/inobject.h"
#include "core/conv.h"
#include "frontend/online/screens_C_vt_003ABF84.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"

// FUNCTION: 0x000967d0 ?Activate@COnlineScreen3AC084@@
// Called (this in EAX, the vehicle id pushed) by the online flow states 0x6F4B9, 0x6F6EE and
// 0x6F9BA, on g_screenMgr+0x9500: titles the menu with the vehicle's name.
bool COnlineScreen3AC084::Activate(CgsID vehicle)
{
    SetCurrentScreen(this);

    int index = FindVehicleIndex(vehicle);
    int text;
    if (index >= 0)
        text = index + 0x549;
    else
        text = 0x47B;
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[text]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    m_list.pos = 0;
    m_list.count = 2;
    // The first entry is written through a pointer (lea eax,[esi+8] in the game).
    CMenuItem *item = m_items;
    item->text = g_textBank->strings[0x29C];
    item->enabled = false;
    item->highlight = false;
    m_items[1].text = g_textBank->strings[0x29D];
    m_items[1].enabled = false;
    m_items[1].highlight = false;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_list, m_items, false, kScreenWidth, false);
    return true;
}

// ---- from C_vt_003AC084.cpp (tools/filemerge.py --move) ----
// FUNCTION: 0x000968f0 ?Slot0@COnlineScreen3AC084@@
// Accept fades to the next screen; back, or the online home button (MenuPressed10), backs out.
void COnlineScreen3AC084::Slot0()
{
    if (g_feFade.m_phase == 5) {
        if (g_game.input.MenuAccept(0)) {
            OnlineScreenAccept();
            return;
        }
        if (g_game.input.MenuBack(0)) {
            OnlineScreenBack(3);
            return;
        }
        if (g_game.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_game.input.MenuDown(0) && m_list.Next())
            return;
        if (g_game.input.MenuPressed10(0))
            OnlineScreenBack(0x24);
    }
}
