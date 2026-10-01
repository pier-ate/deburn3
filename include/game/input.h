// Controller input: the pad device state, the per-slot pad queries (CPad), the menu repeat state,
// and CInput, the input object at 0x004AE20C (a member of the game object, g_race+0x706C).
//
// One header for what were include/app/pad.h (CPad, CPadDevice), include/game/input.h (CInput)
// and the CPadSlot/CPadDevice/CInput declarations of include/frontend/fecommon.h (CPadSlot was
// CPad: device at +0x04, stride 0x188).
//
// CPad: one controller slot of CInput (slots at +0x518, stride 0x188), and the device state it
// reads. The methods are the game's "control" queries: each reads one or more analogue values,
// records the time of the last significant input and returns a float in XMM0 (clamped) or a bool.
//
// CInput holds the four controller slots and the per-player rumble (force feedback) state that
// the rumble.cfg tuning values drive (Input/rumble.cfg, registered by 0x1F7C0). Each player has
// two motors: a "small" one driven by a timer (jolt type 0) and a "large" one with an amount, a
// time and a fade (jolt type 1). The per-frame update is 0x17C50.
//
// Header order is address order for the out-of-line copies: MaxF (core/maths.h, 0x198E0) comes
// before CPadRepeat::Update (0x19900) at the head of game_009.
#ifndef GAME_INPUT_H
#define GAME_INPUT_H

#include <math.h>
#include <xmmintrin.h>
#include "core/maths.h"

enum
{
    kPadNumButtons = 28,
};

// Raw state of one Xbox controller, refreshed by the input code (0x1B50C0 range).
struct CPadDevice                       // 0x120 bytes
{
    char  pad00[8];
    bool  connected;                    // +0x08
    bool  wasDown[kPadNumButtons];      // +0x09 previous frame
    bool  isDown[kPadNumButtons];       // +0x25 this frame
    char  pad41[3];
    float value[kPadNumButtons];        // +0x44 analogue value per button / axis half
    char  padB4[0x11c - 0xb4];
    int   port;                         // +0x11C -1 when nothing is connected

    // Pressed this frame (edge).
    bool  JustPressed(int i) const { return isDown[i] && !wasDown[i]; }

    // Bounds-checked read and threshold test, used by the button loops. The two inline layers
    // matter for XMM register choice (flags-investigation.md rule 18).
    float Get(int i) const { if (i >= 0 && i < kPadNumButtons) return value[i]; return 0.0f; }
    int   Down(int i) const;
};

const float kPadDeadZone = 0.15f;       // 0x384A80 (pool)

inline int CPadDevice::Down(int i) const { return Get(i) > kPadDeadZone; }

// MaxF (out-of-line copy 0x000198E0, game_009) is in include/core/maths.h.

// Auto-repeat state of one menu direction or button. Out-of-line copy of Update at 0x00019900
// (this=EAX, value=XMM1, repeat=ECX, dt on the stack, ret 4).
struct CPadRepeat                       // 12 bytes
{
    short pressed;                      // +0x0 fires this frame
    short held;                         // +0x2
    float last;                         // +0x4 previous value
    float timer;                        // +0x8 time to the next repeat

    void Update(float dt, float value, int repeat)
    {
        pressed = 0;
        if (held) {
            if (value > 0.01f) {
                if (repeat) {
                    // Further pushed = faster repeat: 1x up to 0.4, 3x from 0.9, linear between.
                    if (value <= 0.4f) {
                        timer -= dt;
                    } else if (value >= 0.9f) {
                        timer -= dt * 3.0f;
                    } else {
                        float t = (value - 0.4f) * (1.0f / (0.9f - 0.4f));
                        timer -= (t * 2.0f + 1.0f) * dt;
                    }
                    if (timer < 0.0f) {
                        pressed = 1;
                        timer += 0.2f;
                        if (timer < 0.0f)
                            timer = 0.0f;
                    }
                }
            } else {
                held = 0;
            }
        } else if (last < 0.03f && value >= 0.03f) {
            pressed = 1;
            held = 1;
            timer = 0.67f;
        }
        last = value;
    }
};

enum
{
    kMenuLeft, kMenuRight, kMenuUp, kMenuDown,
    kMenuNumRepeats = 27,
};

struct CPad;

// Menu view of one pad: two digital-ish axes and a repeat state per menu input.
struct CMenuInput                       // 0x14C bytes, at CPad+8
{
    float      x;                       // +0x00 left/right, -1..1
    float      y;                       // +0x04 up/down, -1..1
    CPadRepeat rep[kMenuNumRepeats];    // +0x08

    void Update(CPad *pad, float dt);   // 0x00019A10 (this=EDX, pad=EDI, dt on the stack)
};

extern const int g_menuButtons[31];     // 0x00384168 pad input per menu repeat slot

extern volatile float g_timeNow;                // 0x004AE200 (game clock; written by the timer)

struct CPad
{
    int         index;                  // +0x00
    CPadDevice *device;                 // +0x04
    CMenuInput  menu;                   // +0x08
    char        pad154[0x184 - 0x154];
    float       lastActive;             // +0x184 time of the last input above the dead zone

    void  Init(int i, CPadDevice *dev) { index = i; device = dev; lastActive = g_timeNow; }
    int   Down(int i) const { return device->Down(i); }

    // Analogue value of one input, and note the activity. Inlined into every query, including the
    // nine in a row of 0x21210, which a plain `inline` runs out of budget for (hence __forceinline).
    // The bounds check in Get folds away for constant indices; 0x19A10 shows it for a table index.
    __forceinline float Value(int i)
    {
        float v = 0.0f;
        if (device->connected)
            v = device->Get(i);
        if (Abs(v) > kPadDeadZone)
            lastActive = g_timeNow;
        return v;
    }

    // Same, but only counts while the button has just been pressed.
    float PressValue(int i, bool edge)
    {
        float v = 0.0f;
        if (device->connected) {
            v = device->value[i];
            if (edge && !device->JustPressed(i))
                v = 0.0f;
        }
        if (Abs(v) > kPadDeadZone)
            lastActive = g_timeNow;
        return v;
    }

    bool  AnyButton();                  // 0x00020CE0
    int   Button12(bool edge);          // 0x00020D40
    float Accelerate();                 // 0x00020DB0
    float Brake();                      // 0x00020E10
    float SteerX();                     // 0x00020E70
    float Axis0();                      // 0x00020F50
    float Button14();                   // 0x00021030
    float Button17();                   // 0x00021080
    float Button18();                   // 0x000210E0
    float Button19Press();              // 0x00021140
    float Button16();                   // 0x000211B0
    int   IsComboHeld();                // 0x00021210
};

// ---------------------------------------------------------------------------------------------
// CInput

enum
{
    kNumPads    = 4,
    kNumPlayers = 2,
};

struct CInput
{
    char  pad000[0x518];
    CPad  pads[kNumPads];               // +0x518, stride 0x188
    char  m_b38;                        // +0xB38 (signed: read with movsx at 0x787C0)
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

    bool AnyPressed(bool flag);         // 0x00017790 (this ESI, flag AL)
    bool Func_179D0(bool flag);         // 0x000179D0 (this ESI, flag BL)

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

// The instance is CRaceObj::input (g_race+0x706C, 0x004AE20C; include/game/raceobj.h).
extern CPadDevice g_padDevices[kNumPads];   // 0x004AE2A4 (= g_race.input+0x98; addressed absolutely)

extern bool g_752D33;                   // 0x00752D33 (rumble blocked: probably "paused")
extern int  g_557A70;                   // 0x00557A70 (front end: rumble blocked when != 0)
extern float g_timeStep;       // 0x004AE1FC (frame time, seconds)

#endif
