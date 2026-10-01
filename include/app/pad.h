// CPad: one controller slot of the input object (CInput at 0x004AE20C, slots at +0x518, stride
// 0x188), and the device state it reads. The methods are the game's "control" queries: each reads
// one or more analogue values, records the time of the last significant input and returns a
// float in XMM0 (clamped) or a bool.
//
// MERGE ITEM: include/frontend/fecommon.h declares the same objects as CPadSlot/CPadDevice
// (device +0x11C = port). These should become one input header (include/input/pad.h).
#ifndef APP_PAD_H
#define APP_PAD_H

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

// Float max through SSE maxss. Out-of-line copy at 0x000198E0 (first user: game_009).
// MERGE ITEM: belongs in include/core/maths.h.
inline float MaxF(float a, float b)
{
    float r;
    __asm movss xmm0, a
    __asm maxss xmm0, b
    __asm movss r, xmm0
    return r;
}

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

#endif
