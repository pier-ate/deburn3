// The PROGRESS screen (CB3MyBurnoutProgressPage): a menu of four entries. The first three, race, crash and total, only show
// their page in the widget g_widgetMgr.m_progress; the last one, stats, leads on.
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
inline float UnplacedConstants220(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/online/lobbypage.h"
#include "audio/sfxplayer.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "frontend/medalprogress.h"

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C the single help entry

// The first half of Show: becomes current and fills in the menu. `items` must be used for entry 0 and in the call.
static __forceinline void ShowBuildMenu(CB3MyBurnoutProgressPage *screen)
{
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = CFeFade::PHASE_FADE_IN;
    screen->m_list.pos = (unsigned short)screen->m_selection;
    screen->m_list.count = 4;
    CMenuItem *items = screen->m_items;
    items->text = g_textBank->strings[TEXT_PROGRESS_RACE];
    items->disabled = false;
    items->isNew = false;
    screen->m_items[1].text = g_textBank->strings[TEXT_PROGRESS_CRASH];
    screen->m_items[1].disabled = false;
    screen->m_items[1].isNew = false;
    screen->m_items[2].text = g_textBank->strings[TEXT_PROGRESS_TOTAL];
    screen->m_items[2].disabled = false;
    screen->m_items[2].isNew = false;
    screen->m_items[3].text = g_textBank->strings[TEXT_STATS];
    screen->m_items[3].disabled = false;
    screen->m_items[3].isNew = false;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, &screen->m_list, items, false, krScreenWidth, false);
}

// FUNCTION: 0x00080290
// Makes this the current screen: builds the four-entry menu with its caption and help line, opens the
// grid panel and shows the page for the cursor.
bool CB3MyBurnoutProgressPage::Show()
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {   // the loading screen (0x559F8C), not this one (0x55A394)
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    ShowBuildMenu(this);
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[TEXT_PROGRESS]);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_promptBar.Refresh();
    const unsigned short *help = g_textBank->strings[TEXT_HELP_PROGRESS];
    g_singleHelp.list.pos = 0;
    g_singleHelp.text = help;
    g_singleHelp.list.count = 1;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 0);
    g_widgetMgr.m_progress.Open(1);
    int sel = m_selection;
    switch (sel) {
    case 0:
        g_widgetMgr.m_progress.FreeSprites();
        g_widgetMgr.m_progress.m_current = 1;
        g_widgetMgr.m_progress.Layout();
        RefreshPrompts();
        return true;
    case 1:
        g_widgetMgr.m_progress.FreeSprites();
        g_widgetMgr.m_progress.m_current = 2;
        g_widgetMgr.m_progress.Layout();
        RefreshPrompts();
        return true;
    case 2:
        g_widgetMgr.m_progress.FreeSprites();
        g_widgetMgr.m_progress.m_current = 0;
        g_widgetMgr.m_progress.Layout();
        RefreshPrompts();
        return true;
    case 3:
        g_widgetMgr.m_progress.FreeSprites();
        break;
    }
    RefreshPrompts();
    return true;
}

// FUNCTION: 0x000804d0 ?Update@CB3MyBurnoutProgressPage@@UAEXXZ
// Per-frame input of the menu: back leaves (phase 4), up/down move the cursor (re-laying out the grid
// panel), accept on the last entry continues (phase 3).
void CB3MyBurnoutProgressPage::Update()
{
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN)
        return;
    CPad *p = &g_onlinePlayers[g_onlineActivePlayer];
    if (p->menu.rep[kMenuBack].pressed) {
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = CFeFade::PHASE_BACK;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (p->menu.rep[kMenuUp].pressed && m_list.pos) {
        m_list.pos--;
    } else if (p->menu.rep[kMenuDown].pressed && m_list.pos + 1 < m_list.count) {
        m_list.pos++;
    } else {
        if (p->menu.rep[kMenuAccept].pressed && m_list.pos == 3) {
            g_feFade.m_phase = CFeFade::PHASE_FORWARD;
            g_feFade.m_pad = g_game.input.acceptPad;
            g_feFade.m_result = 0;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            if (!g_sfx.m_started) {
                g_sfx.m_started = true;
                if (g_sfx.m_enabled)
                    g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
            }
        }
        return;
    }
    int selected = m_list.pos;
    m_selection = selected;
    switch (selected) {
    case 0:
        g_widgetMgr.m_progress.SetValue(1);
        break;
    case 1:
        g_widgetMgr.m_progress.SetValue(2);
        break;
    case 2:
        g_widgetMgr.m_progress.SetValue(0);
        break;
    case 3:
        g_widgetMgr.m_progress.FreeSprites();
        break;
    }
    RefreshPrompts();
}

// FUNCTION: 0x000806d0 ?RefreshPrompts@CB3MyBurnoutProgressPage@@
// Closes the prompt widget (g_widgetMgr+0xD80) if it is open, then reopens it for the cursor item
// (a word at +8): items 0..2 show it with 0x101, item 3 with 0x105.
void CB3MyBurnoutProgressPage::RefreshPrompts()
{
    if (g_widgetMgr.m_prompts.m_active)
        g_widgetMgr.m_prompts.Release();
    int item = (unsigned short)m_list.pos;
    if (item < 0)
        return;
    if (item > 2) {
        if (item != 3)
            return;
        g_widgetMgr.m_prompts.Prepare(0x105, item);
        return;
    }
    g_widgetMgr.m_prompts.Prepare(0x101, 3);
}
