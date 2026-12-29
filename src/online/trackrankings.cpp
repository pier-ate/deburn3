// Opening the online records' menu for a track, takedowns or lap times (CB3OnlineTrackRecordsMenuPage, g_screenMgr+0x6E20).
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

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants274(float r) { return r * krPopupWidth; }
#include "frontend/onlineflowscreens.h"
#include "frontend/widgetmgr.h"
#include "assets/events.h"

// FUNCTION: 0x000b4650 ?Open@CB3OnlineTrackRecordsMenuPage@@
// As CB3OnlineCrashRecordsMenuPage::Activate: a menu of two entries with the name of a track as its title.
bool CB3OnlineTrackRecordsMenuPage::Open(CgsID track)
{
    SetCurrentScreen(this);

    int index = FindTrackIndex(track);
    int text = GetTrackVariantNameId(index);
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[text]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    CB3OnlineCrashRecordsMenuPage *s = (CB3OnlineCrashRecordsMenuPage *)this;
    s->m_list.pos = 0;
    s->m_list.count = 2;
    CMenuItem *item = s->m_items;
    item->text = g_textBank->strings[TEXT_TOP_TAKEDOWNS];
    item->disabled = false;
    item->isNew = false;
    s->m_items[1].text = g_textBank->strings[TEXT_TOP_LAP_TIMES];
    s->m_items[1].disabled = false;
    s->m_items[1].isNew = false;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, &s->m_list, s->m_items, false, krScreenWidth, false);
    return true;
}
