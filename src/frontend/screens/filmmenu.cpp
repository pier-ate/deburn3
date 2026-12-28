// The EXTRAS screen (CB3MyBurnoutExtrasPage; SFilmMenu is the same object), a menu of films: the video of each of the five
// car series, of all race events complete, of all crash events complete, and the credits.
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
inline float UnplacedConstants213(float r) { return r * krPopupWidth; }
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/felist.h"
#include "frontend/online/gameoptions.h"                // g_vehicleCategory, g_calculatedData
#include "game/input.h"
#include "core/textbank.h"
#include "frontend/fescreen.h"


// The screen's own state: a start position, the list cursor and the eight menu items.
struct SFilmMenu
{
    char       pad00[8];
    short      m_start;                         // +0x08
    char       pad0a[2];
    CFeListPos list;                            // +0x0C
    CMenuItem  items[8];                        // +0x10
};

// Whether any vehicle of the category is unlocked (the loop the game expands five times).
static __forceinline bool AnyUnlocked(int category)
{
    for (int i = 0; i < ONL_NUM_VEHICLE_CLASSES; i++) {
        if (g_vehicleCategory[i] == category && g_calculatedData.m_carUnlocked[i])
            return true;
    }
    return false;
}

// FUNCTION: 0x0007b970 ?PrepareVideosPage@@YA_NPAUSFilmMenu@@@Z
// Opens the screen: makes it current, builds the eight menu items, lists them in the menu widget and shows the title. An
// entry is `disabled` when it is locked: a series' film opens with the first car of the series, the other three by
// m_videoOpen. The button combination of AnyComboHeld opens the last entry, the credits.
// The pointers `items`, `second` and `third` and the order of the stores must stay.
bool PrepareVideosPage(SFilmMenu *screen)
{
    SetCurrentScreen(screen);
    bool none0 = !AnyUnlocked(0);
    bool none1 = !AnyUnlocked(1);
    bool none2 = !AnyUnlocked(2);
    bool none3 = !AnyUnlocked(3);
    bool none4 = !AnyUnlocked(4);
    bool no0 = !g_calculatedData.m_videoOpen[0];
    bool no1 = !g_calculatedData.m_videoOpen[1];
    bool no2 = !g_calculatedData.m_videoOpen[2];
    bool last = no2;
    if (g_game.input.AnyComboHeld())
        last = false;
    screen->list.pos = screen->m_start;
    screen->list.count = 8;
    // g_textBank->strings must be read again for every item.
    CMenuItem *items = screen->items;
    items->text = g_textBank->strings[TEXT_VIEW_COMPACT_VIDEO];
    items->isNew = false;
    items->disabled = none0;
    CMenuItem *second = &screen->items[1];
    second->text = g_textBank->strings[TEXT_VIEW_MUSCLE_VIDEO];
    second->isNew = false;
    second->disabled = none1;
    CMenuItem *third = &screen->items[2];
    third->text = g_textBank->strings[TEXT_VIEW_COUPE_VIDEO];
    third->disabled = none2;
    third->isNew = false;
    screen->items[3].text = g_textBank->strings[TEXT_VIEW_SPORTS_VIDEO];
    screen->items[3].disabled = none3;
    screen->items[3].isNew = false;
    screen->items[4].text = g_textBank->strings[TEXT_VIEW_SUPER_VIDEO];
    screen->items[4].disabled = none4;
    screen->items[4].isNew = false;
    screen->items[5].text = g_textBank->strings[TEXT_VIEW_RACE_EVENTS_VIDEO];
    screen->items[5].disabled = no0;
    screen->items[5].isNew = false;
    screen->items[6].text = g_textBank->strings[TEXT_VIEW_CRASH_EVENTS_VIDEO];
    screen->items[6].disabled = no1;
    screen->items[6].isNew = false;
    screen->items[7].text = g_textBank->strings[TEXT_VIEW_CREDITS];
    screen->items[7].disabled = last;
    screen->items[7].isNew = false;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, &screen->list, items, false,
                              krMenuTotalWidth, false);
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[TEXT_EXTRAS]);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x105, 3);
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====

enum { MENU_UP = 2, MENU_DOWN = 3, MENU_ACCEPT = 4, MENU_BACK = 6 };

// FUNCTION: 0x0007bc60
// While idle: accept picks the highlighted entry (unless locked), back leaves, up/down move.
void CB3MyBurnoutExtrasPage::Update()
{
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN)
        return;

    CPad *pad = &g_game.input.pads[g_game.input.padOfPlayer[0]];
    if (pad->menu.rep[MENU_ACCEPT].pressed && !m_items[m_list.pos].locked) {
        m_result = m_list.pos;
        g_feFade.m_pad = g_game.input.acceptPad;
        g_feFade.m_result = 0;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = CFeFade::PHASE_FORWARD;
        PlayFeStartSound();
    } else if (pad->menu.rep[MENU_BACK].pressed) {
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = CFeFade::PHASE_BACK;
        PlayFeBackSound();
    } else if (pad->menu.rep[MENU_UP].pressed && m_list.pos != 0) {
        m_list.pos--;
    } else if (pad->menu.rep[MENU_DOWN].pressed)
        m_list.Next();
}
