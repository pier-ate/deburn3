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
// Shows the event's title and goal over the waiting cars (CB3ChallengeInfoPage, screens/raceintro.cpp). When the screen is
// over it tells the game mode, which starts the race clock and changes to CB3GameState. With a rolling start the mode does not
// wait for that: the cars drive already, and the screen closes by itself. Online the mode closes it at the common start time.
// Open(closesItself, waitForAccept). When the state is left it asks to end a pause, but for player 0: a pause of the second player
// stays, because only the player who paused can end it (CB3Game's update compares pausedBy with resumeRequest).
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
        case CFrontEndShared::RESULT_DONE_2:
            FeCurrentMode()->OnIntroFinished();
            break;
        }
        break;
    }
}
