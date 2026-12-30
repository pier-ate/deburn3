// The menu of the online rankings, six entries (CB3OnlineRankingsMenuPage, g_screenMgr+0x6DBC).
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
inline float UnplacedConstants268(float r) { return r * krPopupWidth; }
#include "frontend/online/onlinescreens.h"
#include "frontend/widgetmgr.h"

// FUNCTION: 0x000af4d0 ?Activate@CB3OnlineRankingsMenuPage@@
// Called by the online flow states at 0x6F4E8, 0x6F751 and 0x6FB37.
bool CB3OnlineRankingsMenuPage::Activate()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_RECORDS]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_globe.Show();
    m_list.pos = 0;
    m_list.count = 6;
    m_items[0].text = g_textBank->strings[TEXT_TOP_DRIVERS];
    m_items[0].disabled = false;
    CMenuItem *items = m_items;         // must stay, here and only for this entry
    items[1].text = g_textBank->strings[TEXT_CRASH_MASTERS];
    items[1].disabled = false;
    m_items[2].text = g_textBank->strings[TEXT_AGGRESSIVE_RACERS];
    m_items[2].disabled = false;
    m_items[3].text = g_textBank->strings[TEXT_RANKING_LONGEST_ONCOMING];
    m_items[3].disabled = false;
    m_items[4].text = g_textBank->strings[TEXT_RANKING_LONGEST_DRIFT];
    m_items[4].disabled = false;
    m_items[5].text = g_textBank->strings[TEXT_TRACK_RECORDS];
    m_items[5].disabled = false;
    g_widgetMgr.m_scrollVSelect.Setup(&m_list, m_items);
    return true;
}

// FUNCTION: 0x000af610 ?Update@CB3OnlineRankingsMenuPage@@
void CB3OnlineRankingsMenuPage::Update()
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
        if (g_game.input.MenuPressedY(0)) {
            OnlineScreenBack(CFrontEndShared::RESULT_FRIENDS_LIST);
            return;
        }
        if (g_game.input.MenuUp(0) && m_list.Prev())
            return;
        if (g_game.input.MenuDown(0))
            m_list.Next();
    }
}
