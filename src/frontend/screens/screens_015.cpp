// Car-class menu screen set-up (config/tu_split.csv tu 188, 0x7B970-0x7BC60, no XCU segment).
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 213 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants213(float r) { return r * krPopupWidth; }
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/felist.h"
#include "frontend/online/screens_C_vt_003ABECC.h"      // g_vehicleCategory, g_calculatedData
#include "game/input.h"
#include "core/textbank.h"
#include "frontend/fescreen.h"


// The screen's own state (this=EAX): a start position, the list cursor and the eight menu items.
struct SClassMenu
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

// FUNCTION: 0x0007b970 ?OpenClassMenu7B970@@YA_NPAUSClassMenu@@@Z (f6c 16 -> MATCH: the first three items are
// written through their own CMenuItem pointers (`items` = the array, also Setup's argument, then `second`, `third`),
// items 3-7 through screen->items[k], in plain source order (highlight before enabled in items 0/1). The `items`
// local gives the game's registers (pos copy AX, list ECX, items EAX); each pointer local moves the two Setup
// leas one step later (no pointer: both before item 2's text store; `third`: list in place, items 5 instructions
// early; `second` too: both in place). Every item through its own pointer matches as well; `items[1]` / `items + 1`
// instead of `&screen->items[1]` does not (8). History: esc616 32 -> 16 with `bool *` highlight slots; esc505 101 -> 33 from the driver's stand-ins only: Refresh 0xD3AF0 with a second value live across its clobber call (this then lands in EDI, the game's register; the screen copy from EAX into ESI and the EDI constant 3 came back with it) and SetText 0xC9240 storing style before this (style EAX, this ECX); esc515 33 -> 32: the driver now includes the real AnyComboHeld/GetPads bodies (game_002.cpp), AnyComboHeld conv SAME (this=EDX); left: the item flag store order (the game keeps source order: items 0/1 highlight first, 2-7 enabled first, as if the flag slots were aliased; ours always stores enabled first; flags written through a forceinline `bool *` helper, a `bool en[8]` array (45) and last as if/else (159) did not move it), the list.pos copy register (game AX, ours CX) and the Setup list/items lea registers (source order of highlight/enabled does not move it) and the Setup list/items push order; old note: the first ~90 lines (entry, the category scans, flag stores) are identical; differences: the game copies the screen from EAX into ESI after the pushes (ours has it in ESI directly plus an extra push ebp) and keeps the constant 3 in EDI (category-3 compare and Func_D4700's third argument) where ours uses immediates; tried: 1 build, untried: shared `3` variable, item store order)
// M32: the cached `strings` local (took EBP) is gone and the driver escapes &g_textBank, so the item stores reload
// g_textBank->strings like the game; open: screen arrives in ESI (game EAX, copied), constant 3 not in EDI.
// Opens the car-class menu: makes the screen current, builds the eight menu items (a class is
// enabled when it has an unlocked vehicle), lists them in the menu widget and shows the title.
bool OpenClassMenu7B970(SClassMenu *screen)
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
    // g_textBank->strings is re-read for every item (no cached `strings` local: it would take EBP).
    CMenuItem *items = screen->items;
    items->text = g_textBank->strings[0x2F94 / 4];
    items->highlight = false;
    items->enabled = none0;
    CMenuItem *second = &screen->items[1];
    second->text = g_textBank->strings[0x2F98 / 4];
    second->highlight = false;
    second->enabled = none1;
    CMenuItem *third = &screen->items[2];
    third->text = g_textBank->strings[0x2F9C / 4];
    third->enabled = none2;
    third->highlight = false;
    screen->items[3].text = g_textBank->strings[0x2FA0 / 4];
    screen->items[3].enabled = none3;
    screen->items[3].highlight = false;
    screen->items[4].text = g_textBank->strings[0x2FA4 / 4];
    screen->items[4].enabled = none4;
    screen->items[4].highlight = false;
    screen->items[5].text = g_textBank->strings[0x2FAC / 4];
    screen->items[5].enabled = no0;
    screen->items[5].highlight = false;
    screen->items[6].text = g_textBank->strings[0x2FB0 / 4];
    screen->items[6].enabled = no1;
    screen->items[6].highlight = false;
    screen->items[7].text = g_textBank->strings[0x2FA8 / 4];
    screen->items[7].enabled = last;
    screen->items[7].highlight = false;
    // esc366: the nine-argument Setup (the game pushes b1C=false before the width and passes flag=false in CL)
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &screen->list, items, false,
                              krMenuTotalWidth, false);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x2F8C / 4]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====

// ---- C_vt_003ABEC4.cpp until q2x (tools/filemerge.py) ----
enum { MENU_UP = 2, MENU_DOWN = 3, MENU_ACCEPT = 4, MENU_BACK = 6 };

// FUNCTION: 0x0007bc60
// While idle: accept picks the highlighted entry (unless locked), back leaves, up/down move.
void C_vt_003ABEC4::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;

    CPad *pad = &g_game.input.pads[g_game.input.padOfPlayer[0]];
    if (pad->menu.rep[MENU_ACCEPT].pressed && !m_items[m_list.pos].locked) {
        m_result = m_list.pos;
        g_feFade.m_pad = g_game.input.m_b38;
        g_feFade.m_result = 0;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    } else if (pad->menu.rep[MENU_BACK].pressed) {
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        PlayFeBackSound();
    } else if (pad->menu.rep[MENU_UP].pressed && m_list.pos != 0) {
        m_list.pos--;
    } else if (pad->menu.rep[MENU_DOWN].pressed)
        m_list.Next();
}
