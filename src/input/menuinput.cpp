// CInput: the menu buttons of a player, the pads a player may use, controller rumble, and how long a player has been idle.
//
// The Menu.. functions ask whether a button went down in this step on one of the pads that `player` (0, 1, or -1 for anybody) may use;
// GetPads says which these are. A direction that is held counts again and again (auto-repeat, menurepeat.cpp).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include <string.h>
#include "game/input.h"
#include "core/rdataconst.h"
#include "core/conv.h"
#include "frontend/fefade.h"
#include "core/inobject.h"
#include "game/b3game.h"
#include "game/racers.h"

// FUNCTION: 0x00017750
// False while the controller of a player who has one is unplugged ("controller removed").
bool CInput::ActivePadsConnected()
{
    for (char i = 0; i < kNumPlayers; i++) {
        if (padAssigned[i] && pads[padOfPlayer[i]].device->port == -1)
            return false;
    }
    return true;
}

// FUNCTION: 0x00017790
// Remembers in acceptPad which pad it was; the screens pass that on (CFrontEndShared::m_pad).
bool CInput::MenuAccept(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[kMenuAccept].pressed) {
            acceptPad = i;
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x000177d0
bool CInput::MenuSelect(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[kMenuSelect].pressed) {
            acceptPad = i;
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x00017810
bool CInput::MenuBack(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[kMenuBack].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017850
bool CInput::MenuUp(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[kMenuUp].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017890
bool CInput::MenuDown(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[kMenuDown].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x000178d0
bool CInput::MenuLeft(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[kMenuLeft].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017910
bool CInput::MenuRight(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[kMenuRight].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017950
bool CInput::MenuPressedX(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[kMenuX].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017990
bool CInput::MenuPressedY(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[kMenuY].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x000179d0 ?StartButtonPressed@CInput@@QAE_N_ND@Z
// The Start button (input 12) of the player's pads, with `edge` only on the frame in which it goes down. kPoint15
// is the pads' dead zone; it must stay the named constant.
bool CInput::StartButtonPressed(bool edge, char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        CPad *pad = list[i];
        if (pad) {
            CPadDevice *device = pad->device;
            float v = 0.0f;
            if (device->connected) {
                v = device->value[kPadStart];
                if (edge && !device->JustPressed(kPadStart))
                    v = 0.0f;
            }
            if (Abs(v) > kPoint15)
                pad->lastActive = g_timeNow;
            if (v > 0.0f) {
                acceptPad = i;
                return true;
            }
        }
    }
    return false;
}

// FUNCTION: 0x00017a70
bool CInput::MenuPressedLeftTrigger(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[kMenuLeftTrigger].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017ab0
bool CInput::MenuPressedRightTrigger(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[kMenuRightTrigger].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017af0
bool CInput::MenuLeftTrigger(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[kMenuLeftTriggerAgain].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017b30
bool CInput::MenuRightTrigger(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[kMenuRightTriggerAgain].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017b70
// Whether somebody holds the button combination that opens the last film, the credits (IsComboHeld, app/padcombo.cpp).
bool CInput::AnyComboHeld()
{
    CPad *list[kNumPads];
    GetPads(list, -1);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->IsComboHeld())
            return true;
    }
    return false;
}

// FUNCTION: 0x00017bb0
// The pads a player may use: every pad for player -1; the player's own pad once one is
// assigned; otherwise every pad that no active player has claimed.
void CInput::GetPads(CPad *out[kNumPads], char player)
{
    if (player < 0) {
        for (char i = 0; i < kNumPads; i++)
            out[i] = &pads[i];
        return;
    }
    if (padAssigned[player]) {
        memset(out, 0, sizeof(CPad *) * kNumPads);
        out[padOfPlayer[player]] = &pads[padOfPlayer[player]];
        return;
    }
    for (char i = 0; i < kNumPads; i++)
        out[i] = &pads[i];
    for (char p = 0; p < kNumPlayers; p++) {
        if (padAssigned[p])
            out[padOfPlayer[p]] = 0;
    }
}

#define g_crashSceneActive IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80

// FUNCTION: 0x00017c50
// Runs the two motors of one player for a frame. Returns true when an output changed (the
// caller then sends the new speeds to the controller).
bool CInput::UpdateRumble(char player)
{
    bool changed = false;
    if (!rumbleOn[padOfPlayer[player]])
        return false;

    // In a race only a player who drives feels anything: not one that the computer drives for or who has finished, and nobody in the
    // rolling start, a replay, or the intro and the aftermath of a crash event.
    if (g_game.current && g_game.current != (CStageBase *)&g_frontEnd) {
        if (g_raceState.numLocal > player) {
            CRacer *racer = &g_raceState.racerPool[player];
            if (racer && (racer->progress.aiControlled || racer->progress.state == RACESTATE_FINISHED))
                stop[player] = true;
            if (g_crashSceneActive || g_replayPlaying || racer->progress.state == RACESTATE_ROLLING_START)
                stop[player] = true;
        } else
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
        smallTime[player] -= g_game.clock.m_tickTime;
        if (smallTime[player] <= 0.0f) {
            smallMotor[player] = 0.0f;
            changed = true;
        } else if (smallMotor[player] != 1.0f) {
            smallMotor[player] = 1.0f;
            changed = true;
        }
    }

    // Large motor: the jolt amount; in the last largeFade seconds of the jolt 0.3125 times what it was the frame before, until
    // that is below the steady level; then the steady level.
    if (largeTime[player] > 0.0f) {
        largeTime[player] -= g_game.clock.m_tickTime;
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

enum { kJoltSmall = 0, kJoltLarge = 1 };

// FUNCTION: 0x00017ec0
// A jolt of one of the two motors. Called with the rumble.cfg values ("Big Air jolt type", "... Jolt Amount",
// "... Jolt time", "... Fade time"; input/rumbletuning.cpp). `delay` is not used. `mask` must have bit 0 (CanRumble). No jolt
// starts in a pause, in a replay or while a screen of the menus is open.
void CInput::Jolt(int type, int player, float amount, float time, float delay, float fade,
                  unsigned mask)
{
    CONV_STACK(type);       // ONLY-MATCHING, all three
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
// Seconds; the small motor has no levels. Lengthens a jolt that runs, never shortens it.
void CInput::JoltSmall(char player, float time, unsigned mask)
{
    if (rumbleOff || g_replayPlaying || g_frontEndShared.m_screen)
        return;
    if (CanRumble(player, mask) && time > smallTime[player])
        smallTime[player] = time;
}

// FUNCTION: 0x00017f60
// Takes the place of a jolt that runs only if it is stronger.
void CInput::JoltLarge(char player, float amount, float time, float fade, unsigned mask)
{
    if (rumbleOff || g_replayPlaying || g_frontEndShared.m_screen)
        return;
    if (CanRumble(player, mask) && amount > largeAmount[player]) {
        largeTime[player] = time;
        largeFade[player] = fade;
        largeAmount[player] = amount;
        if (amount > 0.999999f)
            largeAmount[player] = 0.999999f;
    }
}

// FUNCTION: 0x00017ff0
// The steady level of the large motor (0 to 1, of which 0.9 is taken), which stays until it is set again.
void CInput::SetLargeHold(char player, float level, unsigned mask)
{
    if (rumbleOff || g_replayPlaying || g_frontEndShared.m_screen)
        return;
    if (CanRumble(player, mask) && level != largeHold[player])
        largeHold[player] = level * 0.9f;
}

// FUNCTION: 0x00018050
bool CInput::Init()
{
    for (char i = 0; i < kNumPads; i++) {
        pads[i].Init(i, &g_padDevices[i]);
        rumbleOn[i] = false;
    }
    for (char p = 0; p < kNumPlayers; p++) {
        padOfPlayer[p] = p;
        padAssigned[p] = 0;
        smallMotor[p] = 0.0f;
        largeMotor[p] = 0.0f;
        largeHold[p] = 0.0f;
        smallTime[p] = 0.0f;
        largeTime[p] = 0.0f;
        largeAmount[p] = 0.0f;
        largeFade[p] = 0.0f;
        stop[p] = false;
        m_b80[p] = -1.0f;
        m_b88[p] = -1.0f;
    }
    acceptPad = false;
    rumbleOff = false;
    return true;
}

// FUNCTION: 0x00018110
// Clears every pad's menu axes and auto-repeat states. `last` is 1, as if every button were down: one that really is must be let go
// before it counts.
bool CInput::ResetMenus()
{
    for (char i = 0; i < kNumPads; i++) {
        CMenuInput &menu = pads[i].menu;
        menu.x = 0.0f;
        menu.y = 0.0f;
        for (char r = 0; r < kMenuNumRepeats; r++) {
            menu.rep[r].pressed = 0;
            menu.rep[r].held = 0;
            menu.rep[r].last = 1.0f;
            menu.rep[r].timer = 0.0f;
        }
    }
    return true;
}

// FUNCTION: 0x00018170
// The end of Poll (padassignment.cpp), once per step of the game: the rumble, then every pad's menu input.
void CInput::Update()
{
    OutputRumble();
    for (char i = 0; i < kNumPads; i++) {
        if (pads[i].AnyButton())
            pads[i].lastActive = g_timeNow;
        pads[i].menu.Update(&pads[i], g_timeStep);
    }
}

// FUNCTION: 0x000181c0
// Seconds since the player's pads last saw any input. After some time without one the title screen shows a film (titlescreen.cpp).
float CInput::IdleTime(char player)
{
    float idle = 100000000.0f;
    CPad *list[kNumPads];
    GetPads(list, player);
    float now = g_timeNow;
    for (char i = 0; i < kNumPads; i++) {
        if (list[i]) {
            float t = now - list[i]->lastActive;
            if (t < idle)
                idle = t;
        }
    }
    return idle;
}

// FUNCTION: 0x00018210
// Starts the time of IdleTime anew.
void CInput::MarkActive(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i])
            list[i]->lastActive = g_timeNow;
    }
}

// FUNCTION: 0x00018250
// Stops the motors of the pads that the players use (OutputRumble) and ends the pause's hold on them (`rumbleOff`;
// SetRumblePaused(false) lets them run again).
void CInput::StopRumble()
{
    if (rumbleOff) {
        SetRumblePaused(false);
        rumbleOff = false;
    }
    for (char p = 0; p < kNumPlayers; p++)
        stop[p] = true;
    OutputRumble();
}

// FUNCTION: 0x00018280
// Whether the Black button (input 20) went down this frame on one of player 0's pads. The music player
// goes on to the next song with it.
bool CInput::BlackButtonPressed()
{
    bool pressed = false;
    CPad *list[kNumPads];
    GetPads(list, 0);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i])
            pressed = pressed || (list[i]->device->connected && list[i]->device->JustPressed(kPadBlack));
    }
    return pressed;
}
