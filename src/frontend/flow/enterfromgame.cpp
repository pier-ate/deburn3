// The step of the menu flow from the loading screen into an event or its replay.
#include "frontend/flow.h"

// FUNCTION: 0x00064490
// CB3Game::Update calls this (0x16A6B) when the world of a stage is loaded and the stage begins to run. The front end is a
// stage too, but picks its first state itself (CB3FrontEnd::Prepare, app/feloadtask.cpp).
// An event goes on to CB3GameState. Before a replay the world is loaded again, while the title of the result may still be up:
// only when that title is over (EVENTSTATE_ENDED) does this open the replay, or for a crash event the results. Otherwise
// nothing changes here, and the state of the title goes on by itself.
void CB3MenuFlowFSM::EnterFromGame()
{
    if (g_game.current == (CStageBase *)&g_frontEnd)
        return;

    if (g_replayPlaying) {
        if (g_eventState == EVENTSTATE_ENDED) {
            if (g_game.IsCrashMode())
                SetState(kMenuStatePostEvent, 0);
            else
                SetState(kMenuStateReplay, 0);
        }
    } else
        SetState(kMenuStateGame, 0);
}
