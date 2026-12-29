// Sending the rumble of all players to their pads.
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
#include "game/input.h"
#include "game/savegame.h"
#include "net/netsession_min.h"
#include "gamemodes/savestate.h"
#include "cg1/statemachine.h"
#include <xtl.h>

// FUNCTION: 0x00021b40
// Called once per step of the game by CInput::Update: runs the motors of each player who has a pad for a step, and sends their speeds to
// the pad when one has changed (SendRumble and UpdateRumble, game/input.h). Not in a pause (rumbleOff).
void CInput::OutputRumble()
{
    if (rumbleOff)
        return;
    for (unsigned p = 0; p < kNumPlayers; p++)
        SendRumble(p);
}
#include <string.h>
