// Menu-flow state that waits for the pause menu to be called (CB3EventState, g_menuFlow+0x1F8). No code is known that enters
// it: during an event CB3GameState (inevent.cpp) is the current state and does the same.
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

// FUNCTION: 0x000673e0
// Opens the pause menu once a player has paused the game (pausedBy) and nobody has asked to go on (resumeRequest).
void CB3EventState::OnMessage(int msg, int a, int b, int c)
{
    if (msg == STATEMSG_UPDATE && g_game.pausedBy != -1 && g_game.resumeRequest == -1)
        g_menuFlow.SetState(kMenuStatePause, 0);
}
