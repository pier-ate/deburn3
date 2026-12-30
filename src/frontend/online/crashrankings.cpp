// The online records' menu for a crash event: CRASH or TEAM CRUSH (CB3OnlineCrashRecordsMenuPage).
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
#include "assets/progressiondata.h"
#include "core/inobject.h"
#include "core/conv.h"
#include "frontend/online/crashboard.h"
#include "game/b3game.h"
#include "gamemodes/gamemode.h"

// FUNCTION: 0x000967d0 ?Activate@CB3OnlineCrashRecordsMenuPage@@
// Called by the online flow states at 0x6F4B9, 0x6F6EE and 0x6F9BA, on g_screenMgr+0x9500: titles the menu with the
// crash event's name.
bool CB3OnlineCrashRecordsMenuPage::Activate(CgsID crashEvent)
{
    SetCurrentScreen(this);

    int index = FindCrashEventIndex(crashEvent);
    int text;
    if (index >= 0)
        text = index + TEXT_CRASH_EVENT_NAME_CAPITALS;
    else
        text = TEXT_LOBBY_INVALID_GAME_ID;
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[text]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    m_list.pos = 0;
    m_list.count = 2;
    // The first entry must be written through a pointer.
    CMenuItem *item = m_items;
    item->text = g_textBank->strings[TEXT_RANKING_CRASH];
    item->disabled = false;
    item->isNew = false;
    m_items[1].text = g_textBank->strings[TEXT_RANKING_TEAM_CRUSH];
    m_items[1].disabled = false;
    m_items[1].isNew = false;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_list, m_items, false, krScreenWidth, false);
    return true;
}

// FUNCTION: 0x000968f0 ?Update@CB3OnlineCrashRecordsMenuPage@@
// Accept fades to the next screen, back leaves, Y opens the friends list.
void CB3OnlineCrashRecordsMenuPage::Update()
{
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
        if (g_game.input.MenuAccept(0)) {
            OnlineScreenAccept();
            return;
        }
        if (g_game.input.MenuBack(0)) {
            OnlineScreenBack(CFrontEndShared::RESULT_BACK);
            return;
        }
        if (g_game.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_game.input.MenuDown(0) && m_list.Next())
            return;
        if (g_game.input.MenuPressedY(0))
            OnlineScreenBack(CFrontEndShared::RESULT_FRIENDS_LIST);
    }
}
