// Rumble jolts (config/tu_split.csv tu 10, 0x17EC0-0x17FF0). See include/game/input.h.
#include "game/input.h"
#include "core/conv.h"
#include "frontend/fefade.h"

enum { kJoltSmall = 0, kJoltLarge = 1 };

// FUNCTION: 0x00017ec0
// Called with the rumble.cfg values ("Big Air jolt type", "... Jolt Amount", "... Jolt time",
// "... Fade time"), e.g. from 0x196B47.
void CInput::Jolt(int type, int player, float amount, float time, float delay, float fade,
                  unsigned mask)
{
    CONV_STACK(type);       // M38: the game keeps type and player on the stack (ret 0x14)
    CONV_STACK(player);
    CONV_STACK(delay);
    switch (type) {
    case kJoltSmall:
        JoltSmall(player, time, mask);
        break;
    case kJoltLarge:
        JoltLarge(player, amount, time, fade, mask);
        break;
    }
}

// FUNCTION: 0x00017f00
void CInput::JoltSmall(char player, float time, unsigned mask)
{
    if (rumbleOff || g_noFrontEndReturn || g_feFade.m_screen)
        return;
    if (CanRumble(player, mask) && time > smallTime[player])
        smallTime[player] = time;
}

// FUNCTION: 0x00017f60
void CInput::JoltLarge(char player, float amount, float time, float fade, unsigned mask)
{
    if (rumbleOff || g_noFrontEndReturn || g_feFade.m_screen)
        return;
    if (CanRumble(player, mask) && amount > largeAmount[player]) {
        largeTime[player] = time;
        largeFade[player] = fade;
        largeAmount[player] = amount;
        if (amount > 0.999999f)
            largeAmount[player] = 0.999999f;
    }
}
