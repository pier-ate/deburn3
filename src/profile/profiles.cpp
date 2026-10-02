// Rumble output, profiles and lock-record classes (config/tu_split.csv tu 30, 0x21B40-0x22520).
// The split notes this range may hold several TUs; 0x21B40 is an input function.
#include "game/input.h"

// FUNCTION: 0x00021b40
// Sends each active player's motor levels to their pad.
void CInput::OutputRumble()
{
    if (rumbleOff)
        return;
    for (unsigned p = 0; p < kNumPlayers; p++)
        SendRumble(p);
}
