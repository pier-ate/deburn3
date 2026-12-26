// Open of the online screen COnlineScreen6E20 (g_screenMgr+0x6E20; config/tu_split.csv tu 276,
// 0xB4650-0xB476F, .CRT$XCU segment 261: headers H1 H2 H3 H5 H4 H6).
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 274 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants274(float r) { return r * krPopupWidth; }
#include "frontend/flow_p15.h"
#include "frontend/widgetmgr.h"
#include "assets/events.h"

// FUNCTION: 0x000b4650 ?Open@COnlineScreen6E20@@
// Sibling of COnlineScreen3AC084::Activate (this in EAX, the vehicle id pushed): titles the menu
// with the name of the track variant the vehicle id names.
bool COnlineScreen6E20::Open(CgsID vehicle)
{
    SetCurrentScreen(this);

    int index = FindTrackIndex(vehicle);
    int text = GetTrackVariantNameId(index);
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[text]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    COnlineScreen3AC084 *s = (COnlineScreen3AC084 *)this;
    s->m_list.pos = 0;
    s->m_list.count = 2;
    CMenuItem *item = s->m_items;
    item->text = g_textBank->strings[0x292];
    item->enabled = false;
    item->highlight = false;
    s->m_items[1].text = g_textBank->strings[0x293];
    s->m_items[1].enabled = false;
    s->m_items[1].highlight = false;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &s->m_list, s->m_items, false, kScreenWidth, false);
    return true;
}
