// Menu input queries on CInput, part 2, and the pad list they all use (config/tu_split.csv
// tu 8, 0x17910-0x17C50).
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
#include "game/raceobj.h"
#include "game/racers.h"

// ---- game_001.cpp until q2x (tools/filemerge.py) ----
// FUNCTION: 0x00017750
bool CInput::ActivePadsConnected()
{
    for (char i = 0; i < kNumPlayers; i++) {
        if (m_b3b[i] && pads[padOfPlayer[i]].device->port == -1)
            return false;
    }
    return true;
}

// FUNCTION: 0x00017790
bool CInput::MenuAccept(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[4].pressed) {
            m_b38 = i;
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
        if (list[i] && list[i]->menu.rep[5].pressed) {
            m_b38 = i;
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
        if (list[i] && list[i]->menu.rep[6].pressed)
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
// ---- end of it ----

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
bool CInput::MenuPressed19(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[19].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017990
bool CInput::MenuPressed10(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[10].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x000179d0 ?ButtonAPressed@CInput@@QAE_N_ND@Z
// esc11 constant-hoist order: matches with the dead zone as an extern const (g_k384A80, defined in a nogl harness file), not the kPadDeadZone constexpr (ddcb5)
// Analogue value 12 of the player's pads, optionally only on the frame it was pressed.
bool CInput::ButtonAPressed(bool edge, char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        CPad *pad = list[i];
        if (pad) {
            CPadDevice *device = pad->device;
            float v = 0.0f;
            if (device->connected) {
                v = device->value[12];
                if (edge && !device->JustPressed(12))
                    v = 0.0f;
            }
            if (Abs(v) > g_k384A80)
                pad->lastActive = g_timeNow;
            if (v > 0.0f) {
                m_b38 = i;
                return true;
            }
        }
    }
    return false;
}

// FUNCTION: 0x00017a70
bool CInput::MenuPressed12(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[12].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017ab0
bool CInput::MenuPressed13(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[13].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017af0
bool CInput::MenuPressed16(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[16].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017b30
bool CInput::MenuPressed17(char player)
{
    CPad *list[kNumPads];
    GetPads(list, player);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i] && list[i]->menu.rep[17].pressed)
            return true;
    }
    return false;
}

// FUNCTION: 0x00017b70
// Tests AL because CPad::IsComboHeld (app_006, 0x21210) returns bool (written as one
// `return a && b && ...;` expression, which still gives the callee's mov eax,1 / xor eax,eax).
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
    if (m_b3b[player]) {
        memset(out, 0, sizeof(CPad *) * kNumPads);
        out[padOfPlayer[player]] = &pads[padOfPlayer[player]];
        return;
    }
    for (char i = 0; i < kNumPads; i++)
        out[i] = &pads[i];
    for (char p = 0; p < kNumPlayers; p++) {
        if (m_b3b[p])
            out[padOfPlayer[p]] = 0;
    }
}

// ---- game_003.cpp until q2x (tools/filemerge.py) ----
#define g_752D80 IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80

// FUNCTION: 0x00017c50
// The frame step is g_game's member (0x4AE1FC = g_game+0x705C), reloaded after the `this`
// stores; the racer range check is open-coded (the out-of-range path stops directly).
// Runs the two motors of one player for a frame. Returns true when an output changed (the
// caller then sends the new speeds to the controller).
bool CInput::UpdateRumble(char player)
{
    bool changed = false;
    if (!rumbleOn[padOfPlayer[player]])
        return false;

    // Stop rumbling outside the race, or when this player is out of it.
    if (g_game.current && g_game.current != (CLink *)&g_frontEnd) {
        if (g_raceState.numLocal > player) {
            CRacer *racer = &g_raceState.racerPool[player];
            if (racer && (racer->progress.out || racer->progress.state == 3))
                stop[player] = true;
            if (g_752D80 || g_noFrontEndReturn || racer->progress.state == 0)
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
        smallTime[player] -= g_game.frameStep705C;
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
        largeTime[player] -= g_game.frameStep705C;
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

// ---- game_004.cpp until q2x (tools/filemerge.py) ----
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

// ---- game_005.cpp until q2x (tools/filemerge.py) ----
// FUNCTION: 0x00017ff0
void CInput::SetLargeHold(char player, float level, unsigned mask)
{
    if (rumbleOff || g_noFrontEndReturn || g_feFade.m_screen)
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
        m_b3b[p] = 0;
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
    m_b38 = false;
    rumbleOff = false;
    return true;
}

// ---- game_006.cpp until q2x (tools/filemerge.py) ----
// FUNCTION: 0x00018110
// Clears every pad's menu axes and auto-repeat states.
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
// Seconds since the player's pads last saw any input.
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
void CInput::StopRumble()
{
    if (rumbleOff) {
        SetRumbleEnabled(false);
        rumbleOff = false;
    }
    for (char p = 0; p < kNumPlayers; p++)
        stop[p] = true;
    OutputRumble();
}

// FUNCTION: 0x00018280
// Button 20 went down this frame on one of player 0's pads.
bool CInput::StartPressed()
{
    bool pressed = false;
    CPad *list[kNumPads];
    GetPads(list, 0);
    for (char i = 0; i < kNumPads; i++) {
        if (list[i])
            pressed = pressed || (list[i]->device->connected && list[i]->device->JustPressed(20));
    }
    return pressed;
}
