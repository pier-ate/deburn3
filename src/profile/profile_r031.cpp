// profile_r031: the game's source file of row 31 of config/xcu/header_profiles.csv. Part of profiles.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "game/input.h"
#include "game/savegame.h"
#include "net/netsession_min.h"
#include "gamemodes/savestate.h"
#include "cg1/statemachine.h"
#include <xtl.h>

// FUNCTION: 0x00021b40
// Sends each active player's motor levels to their pad.
void CInput::OutputRumble()
{
    if (rumbleOff)
        return;
    for (unsigned p = 0; p < kNumPlayers; p++)
        SendRumble(p);
}
#include <string.h>
