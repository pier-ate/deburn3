// The opening of the main menu.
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

// The main menu's fields at the front of CScreenMgr (0x559390): the saved cursor, the five
// items' enabled flags, the state, the list position and the items with their help texts.
struct SMainMenuView
{
    void          *vtable;              // +0x00
    unsigned short cursor;              // +0x04 the cursor to start on
    char           m_06[2];
    bool           enabled[5];          // +0x08 WORLD TOUR, SINGLE EVENT, MULTIPLAYER, XBOX LIVE, DRIVER DETAILS
    char           m_0D[3];
    int            state;               // +0x10
    CFeListPos     list;                // +0x14
    CMenuItem      items[5];            // +0x18
    const unsigned short *help[5];      // +0x40 (a CFeHelpText view: text, then the list)
};

#define g_fe_57BD1E IN_OBJECT(g_netSession, 0x939e, bool *)  // 0x0057BD1E (tested here only; nothing in the XBE writes it by address)

// FUNCTION: 0x00077dc0
// Starts the main menu (SELECT OPTION: BURNOUT 3 WORLD TOUR / SINGLE EVENT / MULTIPLAYER /
// XBOX LIVE / DRIVER DETAILS): makes it the current screen, fills the five items (texts 0xD0, 0xD1,
// 0xD2, 0x90, 0xD3) and their help lines (0xD4..0xD8), lays out the menu, the title (text 0xC9), the
// help bar and the scroll text, stops the front-end movie and puts the music back to mode 1.
bool __stdcall PrepareMainMenuPage(CScreenMgr *mgr)
{
    CONV_STACK(mgr);        // ONLY-MATCHING
    SMainMenuView *v = (SMainMenuView *)mgr;
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = mgr;
    g_feFade.m_startFlag = false;
    g_feFade.m_phase = 2;
    g_feFade.m_timer = 0.0f;
    // Must stay written out item by item, each with these three locals.
#define MAIN_MENU_ITEM(i, str) { \
    CMenuItem *it = &v->items[i]; \
    const unsigned short *text = g_textBank->strings[str]; \
    bool enabled = v->enabled[i]; \
    it->text = text; \
    it->enabled = enabled; \
    it->highlight = false; }
    MAIN_MENU_ITEM(0, 0x340 / 4)
    MAIN_MENU_ITEM(1, 0x344 / 4)
    MAIN_MENU_ITEM(2, 0x348 / 4)
    MAIN_MENU_ITEM(3, 0x240 / 4)
    MAIN_MENU_ITEM(4, 0x34C / 4)
#undef MAIN_MENU_ITEM
    v->help[0] = g_textBank->strings[0x350 / 4];
    v->help[1] = g_textBank->strings[0x354 / 4];
    v->help[2] = g_textBank->strings[0x358 / 4];
    v->help[3] = g_textBank->strings[0x35C / 4];
    v->help[4] = g_textBank->strings[0x360 / 4];
    CFeListPos *list = &v->list;
    list->pos = v->cursor;
    list->count = 5;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, v->items, false, 480.0f, false);
    g_widgetMgr.m_heading.SetText(4, g_textBank->strings[0x324 / 4]);
    g_widgetMgr.m_background.Open(1);
    g_widgetMgr.m_helpBar.SetHelp((const CFeHelpText *)v->help, krPopupTop, &v->list, 0);
    // Both arms show the same prompts, but the game still reads the flag (0x77F6F): must stay.
    if (g_fe_57BD1E)
        g_widgetMgr.m_prompts.Prepare(0x104, 3);
    else
        g_widgetMgr.m_prompts.Prepare(0x104, 3);
    g_widgetMgr.m_promptBar.Refresh();
    v->state = 1;
    g_frontEnd.StopMovie();
    g_musicPlayer.SetMode(1);
    return true;
}
