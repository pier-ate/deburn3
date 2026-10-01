// Per-frame rumble update (config/tu_split.csv tu 9, 0x17C50-0x17EC0). See include/game/input.h.
#include "game/input.h"
#include "game/raceobj.h"
#include "game/racers.h"

extern bool g_752D80;                   // 0x00752D80

// FUNCTION: 0x00017c50  (NONMATCHING: logic and block layout match; (1) the original does `cmp [count],ecx; jle` with `push esi` earlier, (2) it subtracts g_timeStep as a memory operand in each motor block, where this build loads it once into XMM2 before the first branch)
// Runs the two motors of one player for a frame. Returns true when an output changed (the
// caller then sends the new speeds to the controller).
bool CInput::UpdateRumble(char player)
{
    bool changed = false;
    if (!rumbleOn[padOfPlayer[player]])
        return false;

    // Stop rumbling outside the race, or when this player is out of it.
    if (g_race.current && g_race.current != (CLink *)&g_feLoader) {
        CRacer *racer = GetRacer(player);
        if (racer && (racer->progress.out || racer->progress.state == 3))
            stop[player] = true;
        if (!racer || g_752D80 || g_752D33 || racer->progress.state == 0)
            stop[player] = true;
    }

    if (stop[player]) {
        smallMotor[player] = 0.0f;
        largeMotor[player] = 0.0f;
        smallTime[player] = 0.0f;
        largeTime[player] = 0.0f;
        largeHold[player] = 0.0f;
        largeAmount[player] = 0.0f;
        largeFade[player] = 0.0f;
        stop[player] = false;
        return true;
    }

    // Small motor: full speed while its timer runs.
    if (smallTime[player] > 0.0f) {
        smallTime[player] -= g_timeStep;
        if (smallTime[player] <= 0.0f) {
            smallMotor[player] = 0.0f;
            changed = true;
        } else if (smallMotor[player] != 1.0f) {
            smallMotor[player] = 1.0f;
            changed = true;
        }
    }

    // Large motor: the jolt amount, faded out over the last part of the jolt, then the
    // steady level.
    if (largeTime[player] > 0.0f) {
        largeTime[player] -= g_timeStep;
        if (largeTime[player] <= 0.0f) {
            if (largeHold[player] != largeMotor[player]) {
                largeMotor[player] = largeHold[player];
                changed = true;
            }
            largeAmount[player] = 0.0f;
        } else if (largeTime[player] > largeFade[player]) {
            if (largeMotor[player] != largeAmount[player]) {
                largeMotor[player] = largeAmount[player];
                changed = true;
            }
        } else {
            float fade = largeAmount[player] * 0.3125f;
            if (fade > largeHold[player]) {
                if (largeMotor[player] != fade) {
                    largeMotor[player] = fade;
                    largeAmount[player] = fade;
                    changed = true;
                }
            } else if (largeMotor[player] != largeHold[player]) {
                largeMotor[player] = largeHold[player];
                largeAmount[player] = largeHold[player];
                changed = true;
            }
        }
    } else if (largeHold[player] != largeMotor[player]) {
        largeMotor[player] = largeHold[player];
        changed = true;
    }
    return changed;
}
