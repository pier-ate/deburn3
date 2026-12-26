// Online menu screen C_vt_003ABDEC (g_screenMgr+0x6DBC) (config/tu_split.csv tu 270,
// 0xAF4D0-0xAF7A1, .CRT$XCU segment 255: headers H1 H2 H3 H5 H4 H6).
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 268 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants268(float r) { return r * krPopupWidth; }
#include "frontend/online/onlinescreens.h"
#include "frontend/widgetmgr.h"

// FUNCTION: 0x000af4d0 ?Activate@COnlineScreen3ABDEC@@
// Called (this on the stack) by the online flow states 0x6F4E8, 0x6F751 and 0x6FB37.
bool COnlineScreen3ABDEC::Activate()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[0x283]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w5D60.Show();
    m_list.pos = 0;
    m_list.count = 6;
    m_items[0].text = g_textBank->strings[0x287];
    m_items[0].enabled = false;
    CMenuItem *items = m_items;         // (a named copy of the array pointer gives the game's `lea ecx,[ebp+4]` order)
    items[1].text = g_textBank->strings[0x288];
    items[1].enabled = false;
    m_items[2].text = g_textBank->strings[0x28A];
    m_items[2].enabled = false;
    m_items[3].text = g_textBank->strings[0x28D];
    m_items[3].enabled = false;
    m_items[4].text = g_textBank->strings[0x28E];
    m_items[4].enabled = false;
    m_items[5].text = g_textBank->strings[0x28F];
    m_items[5].enabled = false;
    g_widgetMgr.m_w0C8C.Setup(&m_list, m_items);
    return true;
}

// FUNCTION: 0x000af610 ?Slot0@COnlineScreen3ABDEC@@
void COnlineScreen3ABDEC::Slot0()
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
        if (g_game.input.MenuPressed10(0)) {
            OnlineScreenBack(0x24);
            return;
        }
        if (g_game.input.MenuUp(0) && m_list.Prev())
            return;
        if (g_game.input.MenuDown(0))
            m_list.Next();
    }
}
