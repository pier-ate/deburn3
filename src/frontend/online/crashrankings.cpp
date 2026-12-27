// The online rankings' menu of two entries for a crash event (CB3OnlineCrashRecordsMenuPage).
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
#include "core/consts/highlightfade.h"

// The file's own constants, in the game's order: none.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants251(float r) { return r * krPopupWidth; }
#include "frontend/online/onlinescreens.h"
#include "frontend/widgetmgr.h"
#include "assets/vehicledb.h"
#include "core/inobject.h"
#include "core/conv.h"
#include "frontend/online/crashboard.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"

// FUNCTION: 0x000967d0 ?Activate@CB3OnlineCrashRecordsMenuPage@@
// Called by the online flow states at 0x6F4B9, 0x6F6EE and 0x6F9BA, on g_screenMgr+0x9500: titles the menu with the
// crash event's name (`vehicle` is the event's id).
bool CB3OnlineCrashRecordsMenuPage::Activate(CgsID vehicle)
{
    SetCurrentScreen(this);

    int index = FindCrashEventIndex(vehicle);
    int text;
    if (index >= 0)
        text = index + 0x549;
    else
        text = 0x47B;
    g_widgetMgr.m_heading.SetText(0xe, g_textBank->strings[text]);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x145, 3);
    g_widgetMgr.m_promptBar.Refresh();
    m_list.pos = 0;
    m_list.count = 2;
    // The first entry must be written through a pointer.
    CMenuItem *item = m_items;
    item->text = g_textBank->strings[0x29C];
    item->enabled = false;
    item->highlight = false;
    m_items[1].text = g_textBank->strings[0x29D];
    m_items[1].enabled = false;
    m_items[1].highlight = false;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_list, m_items, false, krScreenWidth, false);
    return true;
}

// FUNCTION: 0x000968f0 ?Update@CB3OnlineCrashRecordsMenuPage@@
// Accept fades to the next screen; back, or the online home button (MenuPressed10), backs out.
void CB3OnlineCrashRecordsMenuPage::Update()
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
        if (g_game.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_game.input.MenuDown(0) && m_list.Next())
            return;
        if (g_game.input.MenuPressed10(0))
            OnlineScreenBack(0x24);
    }
}
