// The screen after an event that shows the takedown targets of a group in which one was just met (CB3AwardPresentationPage):
// "EASY TAKEDOWN ACHIEVED", and the same for advanced, expert and champion. The trophy itself, for all five targets of the group,
// is a film that follows (flow/awards.cpp).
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

// The file's own constants, in the game's order: the table further down.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants187(float r) { return r * krPopupWidth; }
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"

// FUNCTION: 0x00070b40
// Becomes the current screen and shows the targets of group `index` (0..3) with its title.
bool CB3AwardPresentationPage::Show(int index)
{
    SetCurrentScreen(this);
    ((CB3AwardPresentationPage *)g_frontEndShared.m_screen)->m_flag = false;
    g_widgetMgr.m_tabbedDisplay.Setup(CB3TabbedDisplayComponent::LIST_NEW_TROPHIES, 0, 0, index, 1, 1);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_CONTINUE, PADARROW_UP_DOWN);
    g_widgetMgr.m_heading.SetText(HEADING_ICON_4, g_textBank->strings[g_targetGroupTitles[index]]);
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const int g_targetGroupTitles[4] = { TEXT_EASY_TAKEDOWN_ACHIEVED, TEXT_ADVANCED_TAKEDOWN_ACHIEVED,
                                        TEXT_EXPERT_TAKEDOWN_ACHIEVED, TEXT_CHAMPION_TAKEDOWN_ACHIEVED }; // 0x0038E9BC
// ==== end of data ====
