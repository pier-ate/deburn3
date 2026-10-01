// CInput: the input object at 0x004AE20C (a member of the game object, g_race+0x706C).
// Holds the four controller slots and the per-player rumble (force feedback) state that the
// rumble.cfg tuning values drive (Input/rumble.cfg, registered by 0x1F7C0).
//
// Each player has two motors: a "small" one driven by a timer (jolt type 0) and a "large" one
// with an amount, a time and a fade (jolt type 1). The per-frame update is 0x17C50.
//
// MERGE ITEM: include/frontend/fecommon.h declares a partial CInput (+0xB38 as m_b38 and two
// methods at 0x17790/0x179D0); unify the two into one input header.
#ifndef GAME_INPUT_H
#define GAME_INPUT_H

#include "app/pad.h"

enum
{
    kNumPads    = 4,
    kNumPlayers = 2,
};

struct CInput
{
    char  pad000[0x518];
    CPad  pads[kNumPads];               // +0x518, stride 0x188
    bool  m_b38;                        // +0xB38
    char  padOfPlayer[kNumPlayers];     // +0xB39 controller used by each player
    char  m_b3b[kNumPlayers];           // +0xB3B
    bool  rumbleOn[kNumPads];           // +0xB3D per controller (options setting)
    char  padB41[3];
    float smallMotor[kNumPlayers];      // +0xB44 output: 1 while the small-motor timer runs
    float largeMotor[kNumPlayers];      // +0xB4C output of the large motor
    float largeHold[kNumPlayers];       // +0xB54 steady large-motor level
    float smallTime[kNumPlayers];       // +0xB5C small-motor jolt time left
    float largeTime[kNumPlayers];       // +0xB64 large-motor jolt time left
    float largeAmount[kNumPlayers];     // +0xB6C large-motor jolt amount
    float largeFade[kNumPlayers];       // +0xB74 fade time at the end of the jolt
    bool  rumbleOff;                    // +0xB7C global switch (pause etc.)
    bool  stop[kNumPlayers];            // +0xB7D request: clear this player's rumble
    char  padB7F;
    float m_b80[kNumPlayers];           // +0xB80 (-1 when idle)
    float m_b88[kNumPlayers];           // +0xB88 (-1 when idle)

    bool CanRumble(char player, unsigned mask)
    {
        if (!rumbleOn[padOfPlayer[player]])
            return false;
        if (!(mask & 1))
            return false;
        return true;
    }

    bool UpdateRumble(char player);                                       // 0x00017C50
    void Jolt(int type, char player, float amount, float time, float delay,
              float fade, unsigned mask);                                 // 0x00017EC0
    void JoltSmall(char player, float time, unsigned mask);               // 0x00017F00
    void JoltLarge(char player, float amount, float time, float fade,
                   unsigned mask);                                        // 0x00017F60
    void SetLargeHold(char player, float level, unsigned mask);           // 0x00017FF0
    bool Init();                                                          // 0x00018050
};

extern CInput g_input;                  // 0x004AE20C
extern CPadDevice g_padDevices[kNumPads];   // 0x004AE2A4 (= g_input+0x98; addressed absolutely)

extern bool g_752D33;                   // 0x00752D33 (rumble blocked: probably "paused")
extern int  g_557A70;                   // 0x00557A70 (front end: rumble blocked when != 0)
extern float g_timeStep;       // 0x004AE1FC (frame time, seconds)

#endif
