// Front-end screen C_vt_003AC0C8 (a four-row list menu; config/tu_split.csv tu 229, 0x85170-0x85440:
// headers H1 H2 H3 H5 H4 H6).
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 231 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants231(float r) { return r * krPopupWidth; }
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "core/conv.h"

// The screen's layout: the list position (+0x04, m_cursor/m_count) and four rows (+0x08, stride 8).
struct CListScreenView
{
    void       *vptr;                   // +0x00
    CFeListPos  m_list;                 // +0x04
    CMenuItem   m_items[4];             // +0x08
};

// FUNCTION: 0x00085170 ?Activate@C_vt_003AC0C8@@ (w20d 15 -> 4 -> MATCH: it returns bool (the game's `mov al,1`); the body is in the shape of the matched twin 0x85440 (screens_023.cpp): the count through its own `unsigned short *`, a local `items` pointer, `&view->m_list` at the Setup call: that moves both Setup pointer LEAs late as the game has them; earlier tried (no effect): list/items locals taken early, direct this->m_cursor stores, view->m_list stores)
// Becomes the current screen, fills in the four rows, lays the list out and opens the fader.
bool C_vt_003AC0C8::Activate()
{
    CONV_ALIGN_NEED();
    CListScreenView *view = (CListScreenView *)this;
    SetCurrentScreen(this);
    view->m_list.pos = 0;
    unsigned short *count = (unsigned short *)&view->m_list.count;
    *count = 4;
    CMenuItem *items = view->m_items;
    items->text = g_textBank->strings[0x25F4 / 4];
    items->enabled = false;
    items->highlight = false;
    view->m_items[1].text = g_textBank->strings[0x60C / 4];
    view->m_items[1].enabled = false;
    view->m_items[1].highlight = false;
    view->m_items[2].text = g_textBank->strings[0x2B8 / 4];
    view->m_items[2].enabled = false;
    view->m_items[2].highlight = false;
    view->m_items[3].text = g_textBank->strings[0x610 / 4];
    view->m_items[3].enabled = false;
    view->m_items[3].highlight = false;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &view->m_list, items, false, kScreenWidth, false);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x6C4 / 4]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

// FUNCTION: 0x000852b0
// While idle: up/down move the selection, back leaves (phase 4), accept leaves through the
// fade-out (phase 3).
void C_vt_003AC0C8::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    if (g_game.input.MenuUp(0) && m_cursor != 0) {
        m_cursor--;
    } else if (g_game.input.MenuDown(0) && m_cursor + 1 < (unsigned short)m_count) {
        m_cursor++;
    } else if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        PlayFeBackSound();
    } else if (g_game.input.MenuAccept(0)) {
        g_feFade.m_pad = g_game.input.m_b38;
        g_feFade.m_result = 0;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    }
}
