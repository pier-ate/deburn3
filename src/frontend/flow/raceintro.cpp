// Menu-flow state of the title shown at the start of an event (CB3ChallengeInfoState, g_menuFlow+0x1C8).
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
#include "frontend/flow.h"
#include "frontend/femode.h"

// FUNCTION: 0x00066b70
// Shows the event title screen CB3ChallengeInfoPage (g_screenMgr+0xC0C; its Open is 0x722C0) and forwards its result 2 to
// the game mode.
void CB3ChallengeInfoState::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case STATEMSG_LEAVE:
        if (g_game.pausedBy != -1)
            g_game.resumeRequest = 0;
        break;

    case STATEMSG_ENTER: {
        CB3StageLogic *mode = FeCurrentMode();
        if (!g_onlineStage && !mode->HasRollingStart())
            g_screenMgr.m_challengeInfo.Open(false, true);
        else {
            bool closesItself = mode->HasRollingStart();
            g_screenMgr.m_challengeInfo.Open(closesItself, false);
        }
        break;
    }

    case STATEMSG_NOTIFY:
        switch (b) {
        case CFeFade::RESULT_DONE_2:
            FeCurrentMode()->OnIntroFinished();
            break;
        }
        break;
    }
}
