// The opening of the main menu (CB3MainMenuPage). What it does while it is up is in UpdateMenu (0x78160,
// mainmenuupdate.cpp).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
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
inline float UnplacedConstants205(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/felist.h"
#include "frontend/helpbar.h"           // CFeHelpText
#include "core/textbank.h"
#include "app/feloader.h"
#include "audio/musicplayer.h"
#include "core/conv.h"

#define g_lobbyLoggedIn IN_OBJECT(g_netSession, 0x939e, bool *)  // 0x0057BD1E (m_lobby.m_loggedIn: the lobby's HandleResult writes it)

// FUNCTION: 0x00077dc0
// Starts the main menu (SELECT OPTION: BURNOUT 3 WORLD TOUR / SINGLE EVENT / MULTIPLAYER /
// XBOX LIVE / DRIVER DETAILS): makes it the current screen, fills the five items
// and their help lines, opens the menu, the title, the movie behind them, the help bar and
// the button prompts with the panel behind them, stops the movie's sound and puts the menu music back on.
bool __stdcall PrepareMainMenuPage(CScreenMgr *mgr)
{
    CONV_STACK(mgr);        // ONLY-MATCHING
    CB3MainMenuPage *page = &mgr->m_mainMenu;
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = mgr;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    g_frontEndShared.m_timer = 0.0f;
    // Must stay written out item by item, each with these three locals.
#define MAIN_MENU_ITEM(i, str) { \
    CMenuItem *it = &page->m_items[i]; \
    const unsigned short *text = g_textBank->strings[str]; \
    bool disabled = page->m_disabled[i]; \
    it->text = text; \
    it->disabled = disabled; /* a set flag means that the entry can't be picked (UpdateMenu) */ \
    it->isNew = false; }
    MAIN_MENU_ITEM(CB3MainMenuPage::ENTRY_WORLD_TOUR, TEXT_MAIN_MENU_WORLD_TOUR)
    MAIN_MENU_ITEM(CB3MainMenuPage::ENTRY_SINGLE_EVENT, TEXT_MAIN_MENU_SINGLE_EVENT)
    MAIN_MENU_ITEM(CB3MainMenuPage::ENTRY_MULTIPLAYER, TEXT_MAIN_MENU_MULTIPLAYER)
    MAIN_MENU_ITEM(CB3MainMenuPage::ENTRY_XBOX_LIVE, TEXT_MAIN_MENU_XBOX_LIVE)
    MAIN_MENU_ITEM(CB3MainMenuPage::ENTRY_DRIVER_DETAILS, TEXT_MAIN_MENU_DRIVER_DETAILS)
#undef MAIN_MENU_ITEM
    page->m_helpTexts[0] = g_textBank->strings[TEXT_HELP_WORLD_TOUR];
    page->m_helpTexts[1] = g_textBank->strings[TEXT_HELP_SINGLE_EVENT];
    page->m_helpTexts[2] = g_textBank->strings[TEXT_HELP_MULTIPLAYER];
    page->m_helpTexts[3] = g_textBank->strings[TEXT_HELP_ONLINE];
    page->m_helpTexts[4] = g_textBank->strings[TEXT_HELP_DRIVER_DETAILS];
    CFeListPos *list = &page->m_list;
    list->pos = (unsigned short)page->m_entry;
    list->count = 5;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, page->m_items, false, 480.0f, false);
    g_widgetMgr.m_heading.SetText(HEADING_WIDE_PICTURE, g_textBank->strings[TEXT_SELECT_OPTION]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_MOVIE);
    g_widgetMgr.m_helpBar.SetHelp((const CFeHelpText *)page->m_helpTexts, krPopupTop, &page->m_list, 0);
    // Both arms show the same prompts, but the game still reads the flag (0x77F6F): must stay.
    if (g_lobbyLoggedIn)
        g_widgetMgr.m_prompts.Prepare(HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
    else
        g_widgetMgr.m_prompts.Prepare(HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    page->m_state = CB3MainMenuPage::STATE_MENU;
    g_frontEnd.StopMovieSound();
    g_musicPlayer.SetMode(MUSICMODE_MENU);
    return true;
}
