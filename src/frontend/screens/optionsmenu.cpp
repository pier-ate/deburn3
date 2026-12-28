// The SETTINGS screen (CB3MyBurnoutSettingsPage), a menu of four entries: gameplay, audio, controllers, EA Games Trax.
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

// The file's own constants, in the game's order: none.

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

// FUNCTION: 0x00085170 ?Activate@CB3MyBurnoutSettingsPage@@
// Becomes the current screen, fills in the four rows, lays the list out and opens the fader. The pointers `count`
// and `items` must stay (as in 0x85440, noticechoice.cpp).
bool CB3MyBurnoutSettingsPage::Activate()
{
    CONV_ALIGN_NEED();      // ONLY-MATCHING
    CListScreenView *view = (CListScreenView *)this;
    SetCurrentScreen(this);
    view->m_list.pos = 0;
    unsigned short *count = (unsigned short *)&view->m_list.count;
    *count = 4;
    CMenuItem *items = view->m_items;
    items->text = g_textBank->strings[0x25F4 / 4];
    items->disabled = false;
    items->isNew = false;
    view->m_items[1].text = g_textBank->strings[0x60C / 4];
    view->m_items[1].disabled = false;
    view->m_items[1].isNew = false;
    view->m_items[2].text = g_textBank->strings[0x2B8 / 4];
    view->m_items[2].disabled = false;
    view->m_items[2].isNew = false;
    view->m_items[3].text = g_textBank->strings[0x610 / 4];
    view->m_items[3].disabled = false;
    view->m_items[3].isNew = false;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, &view->m_list, items, false, krScreenWidth, false);
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x6C4 / 4]);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x105, 3);
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}

// FUNCTION: 0x000852b0
// While idle: up/down move the selection, back leaves (phase 4), accept leaves through the
// fade-out (phase 3).
void CB3MyBurnoutSettingsPage::Update()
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
        g_feFade.m_pad = g_game.input.acceptPad;
        g_feFade.m_result = 0;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    }
}
