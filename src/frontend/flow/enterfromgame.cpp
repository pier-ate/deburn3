// The menu flow's first state when an event is over or the game comes back to the menus.
#include "frontend/flow.h"

// FUNCTION: 0x00064490
// Called by the race object (0x16A6B) when control comes back to the front end. Unless the
// front-end loader is the current task, picks the menu state to start in.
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
