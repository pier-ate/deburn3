// Front-end screens (config/tu_split.csv tu 200, 0x77DC0-0x780D0, .CRT$XCU segment 192). One
// function: the main menu's start.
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
#include "core/consts/oldnames.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 205 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants205(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/felist.h"
#include "frontend/C_vt_003AB4C0.h"     // CFeHelpText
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

// FUNCTION: 0x00077dc0 (h2l MATCH 23 -> 0: the dead `mov al,[0x57BD1E]` before Func_D4700's pushes is an if / else whose
// two arms are the same call: the arms are merged after code generation, which deletes the test and the branch but not
// the load. Volatile reads, empty class arguments, ternaries and `if (x) {}` do not give it (23-47). Older steps: the
// list fields through a `CFeListPos *list` local (esc377 83), bool return and a `CMenuItem *it` per item (esc535 56), each
// item's text and enabled flag read into locals before the two stores (f9d 23).)
// Starts the main menu (SELECT OPTION: BURNOUT 3 WORLD TOUR / SINGLE EVENT / MULTIPLAYER /
// XBOX LIVE / DRIVER DETAILS; mgr on the stack, ret 4): makes it the current screen in phase 2,
// fills the five items (texts 0xD0, 0xD1, 0xD2, 0x90, 0xD3) and their help lines (0xD4..0xD8),
// lays out the menu, the title (text 0xC9), the help bar and the scroll text, stops the front-end
// movie and puts the music back to mode 1.
bool __stdcall Func_77DC0(CScreenMgr *mgr)
{
    CONV_STACK(mgr);
    SMainMenuView *v = (SMainMenuView *)mgr;
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = mgr;
    g_feFade.m_startFlag = false;
    g_feFade.m_phase = 2;
    g_feFade.m_timer = 0.0f;
    // Straight-line in the game: the text bank pointer is reloaded for every string (the stores alias it).
// esc535: each item filled through its own `CMenuItem *it` (the game's text store comes before the enabled byte).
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
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, v->items, false, 480.0f, false);
    g_widgetMgr.m_w0A98.SetText(4, g_textBank->strings[0x324 / 4]);
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0D08.SetHelp((const CFeHelpText *)v->help, krPopupTop, &v->list, 0);
    // Both arms show the same prompts in the retail build; the flag is still read (0x77F6F).
    if (g_fe_57BD1E)
        g_widgetMgr.m_w0D80.Func_D4700(0x104, 3);
    else
        g_widgetMgr.m_w0D80.Func_D4700(0x104, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    v->state = 1;
    g_frontEnd.StopMovie();
    g_musicPlayer.SetMode(1);
    return true;
}
