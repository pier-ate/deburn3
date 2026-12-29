// The screen in front of a crash event that shows the event's name (CB3CrashIntroPage, g_screenMgr+0xC14).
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
inline float UnplacedConstants194(float r) { return r * krPopupWidth; }
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/femode.h"
#include "assets/progressiondata.h"
#include "core/conv.h"
#include "frontend/fescreen.h"

// FUNCTION: 0x00073ae0
// Becomes the current screen with the name of the crash event as its title ("invalid game id" when
// it is not in the table). Called by the flow state's handler 0x66C00 on enter.
bool CB3CrashIntroPage::Activate()
{
    CONV_ALIGN_NEED();      // ONLY-MATCHING
    CStageBase *stage = g_game.current;
    stage->mode->GetTitleType();        // the answer is not used
    SetCurrentScreen(this);

    int index = FindCrashEventIndex(stage->setup.event);
    int text;
    if (index >= 0)
        text = index + TEXT_CRASH_EVENT_NAME_CAPITALS;
    else
        text = TEXT_LOBBY_INVALID_GAME_ID;
    g_widgetMgr.m_heading.SetText(HEADING_PLAIN, g_textBank->strings[text]);
    g_widgetMgr.m_prompts.Prepare(HINT_CONTINUE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    return true;
}

// FUNCTION: 0x00073ba0
// Waits for player 0 to confirm, or player 1 in split screen (g_splitScreenStage).
void CB3CrashIntroPage::Update()
{
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN &&
        (g_game.input.MenuAccept(0) ||
         (g_game.input.MenuAccept(1) && g_game.current && g_game.current == &g_splitScreenStage)))
        BeginScreenExit(true);
}
