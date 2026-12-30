// Controller input: the pad device state, the per-slot pad queries (CPad), the menu repeat state,
// and CInput, the input object at 0x004AE20C (a member of the game object, g_game+0x706C).
//
// CPad: one controller slot of CInput (slots at +0x518, stride 0x188), and the device state it
// reads. The methods are the game's "control" queries: each reads one or more analogue values,
// records the time of the last significant input and returns a float in XMM0 (clamped) or a bool.
//
// CInput holds the four controller slots and the per-player rumble (force feedback) state that
// the rumble.cfg tuning values drive (Input/rumble.cfg, registered by 0x1F7C0). Each player has
// two motors: a "small" one driven by a timer (jolt type 0) and a "large" one with an amount, a
// time and a fade (jolt type 1). The per-frame update is 0x17C50.
#ifndef GAME_INPUT_H
#define GAME_INPUT_H

#include "core/inobject.h"
#include <math.h>
#include <xmmintrin.h>
#include "core/maths.h"
#include "core/conv.h"                  // MATCH_VOLATILE
#include "cg1/xinputpad.h"              // CXInputPad: the full view of CPadDevice

enum
{
    kPadNumButtons = 28,
};

// State of one Xbox controller, refreshed once per step of the game (CXInputPad::Update 0x1B5180, from CInput::Poll). Which input has
// which index: kPadUp .. below. The right trigger and the axes (23 to 27) never count as down.
struct CPadDevice                       // 0x120 bytes
{
    char  pad00[8];
    bool  connected;                    // +0x08
    bool  wasDown[kPadNumButtons];      // +0x09 in the step before
    bool  isDown[kPadNumButtons];       // +0x25 now: the value is above 0.2
    char  pad41[3];
    float value[kPadNumButtons];        // +0x44 analogue value per button / axis half
    char  padB4[0x11c - 0xb4];
    int   port;                         // +0x11C -1 when nothing is connected

    // Pressed this frame (edge).
    bool  JustPressed(int i) const { return isDown[i] && !wasDown[i]; }

    // Bounds-checked read and threshold test, used by the button loops. Must stay two functions, with
    // the range test in a bool (0x19A10).
    float Get(int i) const { bool valid = i >= 0 && i < kPadNumButtons; if (!valid) return 0.0f; return value[i]; }
    int   Down(int i) const;

    // Clear the device and set the default thresholds: CXInputPad::Init (0x001B5000, this=EDX;
    // cg1/xinputpad.h, src/cg1/input/pad.cpp) on this view. Called by CInput::InitDevices.
    void  Reset() { ((CXInputPad *)this)->Init(); }

    // Rumble motor speeds 0..1: CXInputPad::SetLargeMotor / SetSmallMotor (0x1B50C0 / 0x1B5120,
    // this=ESI, ret 4; words at +0x112 / +0x114).
    void  SetLargeMotor(float speed) { ((CXInputPad *)this)->SetLargeMotor(speed); }
    void  SetSmallMotor(float speed) { ((CXInputPad *)this)->SetSmallMotor(speed); }
};

#if defined(B3_HEADER_CONSTS) || defined(CORE_CONSTS_MATHCONSTS_H) || defined(B3_WHOLE_PROGRAM)
#define kPadDeadZone 0.15f              // a literal in most files; all code reads the one constant at 0x384A80
#else
const float kPadDeadZone = 0.15f;       // 0x384A80 (pool)
#endif

inline int CPadDevice::Down(int i) const { return Get(i) > kPadDeadZone; }

// MaxF (out-of-line copy 0x000198E0, input/menurepeat) is in include/core/maths.h.

// The pad-repeat constants are const objects of the game: 0x384148-0x38415C holds the six of them beside g_menuButtons.
// These two must be read by name (0x19A10); the other four may be literals.
extern const float g_k384148;           // 0x00384148  0.03f: press threshold
extern const float g_k384150;           // 0x00384150  0.67f: delay before the first repeat
#define kPadPressThreshold g_k384148
#define kMenuRepeatDelay   g_k384150    // seconds

// Auto-repeat state of one menu direction or button. Out-of-line copy of Update at 0x00019900
// (this=EAX, value=XMM1, repeat=ECX, dt on the stack, ret 4).
struct CPadRepeat                       // 12 bytes
{
    short pressed;                      // +0x0 fires this frame
    short held;                         // +0x2
    float last;                         // +0x4 previous value
    float timer;                        // +0x8 time to the next repeat

    // Must stay two definitions of one body: Update is a plain function (menurepeat.cpp, 0x19900) which the
    // repeating menu directions call; the four that do not repeat (0x19E50) expand UpdateBody.
    // `value` must come before `dt` (0x19C95).
    void Update(float value, float dt, int repeat);
    __forceinline void UpdateBody(float value, float dt, int repeat)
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
        } else if (last < kPadPressThreshold && value >= kPadPressThreshold) {
            pressed = 1;
            held = 1;
            timer = kMenuRepeatDelay;
        }
        last = value;
    }
};

// The menu inputs, the index of CMenuInput::rep. g_menuButtons says which pad input each one reads.
enum
{
    kMenuLeft, kMenuRight, kMenuUp, kMenuDown,
    kMenuAccept,                        // 4 A or Start
    kMenuSelect,                        // 5 only A
    kMenuBack,                          // 6 B or Back
    kMenuWhiteRepeat = 8,               // White, the only button with auto-repeat
    kMenuStart,                         // 9
    kMenuY,                             // 10
    kMenuLeftTrigger = 12,
    kMenuRightTrigger,                  // 13
    kMenuBlack,                         // 14
    kMenuWhite,                         // 15
    kMenuLeftTriggerAgain,              // 16
    kMenuRightTriggerAgain,             // 17
    kMenuX = 19,
    kMenuXAgain,                        // 20 X, for a second use of the button on the same page
    kMenuYAgain,                        // 21 Y
    kMenuXAgain2,                       // 22 X
    kMenuNumRepeats = 31,              // 0x18110 resets 31; slots 23-26 are the axes without repeat
};

struct CPad;

// The inputs of a pad, the index of CPadDevice's arrays (CXInputPad::Update, cg1/input/pad.cpp). 4 to 11 are the halves of the
// sticks' axes, as buttons.
enum
{
    kPadUp, kPadDown, kPadLeft, kPadRight,
    kPadStart = 12, kPadBack, kPadLeftThumb, kPadRightThumb,
    kPadA, kPadB, kPadX, kPadY, kPadBlack, kPadWhite,
    kPadLeftTrigger, kPadRightTrigger,
    kPadLeftStickX, kPadLeftStickY, kPadRightStickX, kPadRightStickY,
};

// Menu view of one pad: two digital-ish axes and a repeat state per menu input.
struct CMenuInput                       // 0x17C bytes, at CPad+8
{
    float      x;                       // +0x00 left/right, -1..1
    float      y;                       // +0x04 up/down, -1..1
    CPadRepeat rep[kMenuNumRepeats];    // +0x08

    void Update(CPad *pad, float dt);   // 0x00019A10 (this=EDX, pad=EDI, dt on the stack)
};

extern const int g_menuButtons[31];     // 0x00384168 pad input per menu repeat slot

#define g_timeNow IN_OBJECT(g_game, 0x7060, MATCH_VOLATILE float *)  // must be volatile. 0x004AE200 (game clock; written by the timer)

struct CPad
{
    int         index;                  // +0x00
    CPadDevice *device;                 // +0x04
    CMenuInput  menu;                   // +0x08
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
    int   StartButton(bool edge);          // 0x00020D40
    float Accelerate();                 // 0x00020DB0
    float Brake();                      // 0x00020E10
    float SteerX();                     // 0x00020E70
    float SteerY();                      // 0x00020F50
    float LeftThumbButton();                   // 0x00021030
    float ButtonB();                   // 0x00021080
    float ButtonX();                   // 0x000210E0
    float ButtonYPress();              // 0x00021140
    // The same as the inline ButtonA, which CB3HUDImpactTime::Update (0x51230) uses, as an ordinary function at 0x000211B0
    // (padcombo.cpp; this=ECX, ret XMM0), called by CVehicle::GetDrivingControls (0x1180B9). Both must stay.
    float ClampedButtonA();
    float ButtonA()
    {
        float v = Value(16);
        if (v > 1.0f)
            v = 1.0f;
        return v;
    }
    bool  IsComboHeld();                // 0x00021210
};
typedef char CheckSize_CPad[sizeof(CPad) == 0x188 ? 1 : -1];

// ---------------------------------------------------------------------------------------------
// CInput

enum
{
    kNumPads    = 4,
    kNumPlayers = 2,
};

// Per-port connection state at the start of CInput (only `state` is known).
enum { PADPORT_EMPTY = 0, PADPORT_INSERTED = 2 };       // CPadPort::state (kXPadInserted, cg1/xinputpad.h; set in cg1/input/pad.cpp)
struct CPadPort                         // 0x20 bytes
{
    int   state;                        // +0x00 PADPORT_INSERTED while a controller is there
    char  pad04[0x1C];
};

// The "jolt type (0=samll,1=large)" of the tuning values g_rumble..JoltType..: which of the controller's two motors a jolt is for
// (CInput::Jolt).
enum EJoltType
{
    JOLTTYPE_SMALL = 0,
    JOLTTYPE_LARGE = 1
};

struct CInput
{
    CPadPort    ports[kNumPads];        // +0x000
    CPadDevice *active[kNumPads];       // +0x080 opened devices, by port
    int         numActive;              // +0x090
    bool        rumblePaused;          // +0x094 SetRumblePaused has stopped the motors for a pause. Only that function reads it; rumbleOff keeps them off
    char        pad095[3];
    CPadDevice devices[kNumPads];       // +0x098 (0x004AE2A4, also reached as g_padDevices)
    CPad  pads[kNumPads];               // +0x518, stride 0x188
    char  acceptPad;                        // +0xB38 (signed: read with movsx at 0x787C0)
    char  padOfPlayer[kNumPlayers];     // +0xB39 controller used by each player
    char  padAssigned[kNumPlayers];           // +0xB3B
    bool  rumbleOn[kNumPads];           // +0xB3D per controller (options setting)
    char  padB41[3];
    float smallMotor[kNumPlayers];      // +0xB44 output: 1 while the small-motor timer runs
    float largeMotor[kNumPlayers];      // +0xB4C output of the large motor
    float largeHold[kNumPlayers];       // +0xB54 steady large-motor level
    float smallTime[kNumPlayers];       // +0xB5C small-motor jolt time left
    float largeTime[kNumPlayers];       // +0xB64 large-motor jolt time left
    float largeAmount[kNumPlayers];     // +0xB6C large-motor jolt amount
    float largeFade[kNumPlayers];       // +0xB74 fade time at the end of the jolt
    bool  rumbleOff;                    // +0xB7C no rumble for anybody: during a pause, and online while the pause menu is open
    bool  stop[kNumPlayers];            // +0xB7D request: clear this player's rumble
    char  padB7F;
    float m_b80[kNumPlayers];           // +0xB80 (-1 when idle) written, never read
    float m_b88[kNumPlayers];           // +0xB88 (-1 when idle) written, never read

    // Menu queries (input/menuinput.cpp, 0x17750-0x17C4F). `player` is a local player (0/1) or -1
    // for any pad; it arrives in AL and is passed straight on to GetPads.
    bool ActivePadsConnected();                         // 0x00017750 (this=EDX)
    bool MenuAccept(char player);                       // 0x00017790 rep 4: A or Start; sets acceptPad
    bool MenuSelect(char player);                       // 0x000177D0 rep 5: only A; sets acceptPad
    bool MenuBack(char player);                         // 0x00017810 rep 6: B or Back
    bool MenuUp(char player);                           // 0x00017850 rep 2
    bool MenuDown(char player);                         // 0x00017890 rep 3
    bool MenuLeft(char player);                         // 0x000178D0 rep 0
    bool MenuRight(char player);                        // 0x00017910 rep 1
    bool MenuPressedX(char player);                    // 0x00017950
    bool MenuPressedY(char player);                    // 0x00017990
    // Must take (edge, player) in this order (0x8DB53), unlike the other queries.
    bool StartButtonPressed(bool edge, char player);        // 0x000179D0 (value 12), sets acceptPad
    bool MenuPressedLeftTrigger(char player);                    // 0x00017A70
    bool MenuPressedRightTrigger(char player);                    // 0x00017AB0
    bool MenuLeftTrigger(char player);                    // 0x00017AF0 the left trigger again (slot 16; for the pages of the rankings)
    bool MenuRightTrigger(char player);                    // 0x00017B30 the right trigger again (slot 17; for the pages of the rankings)
    bool AnyComboHeld();                                // 0x00017B70 (any pad)
    void GetPads(CPad *out[kNumPads], char player);     // 0x00017BB0 (this=EDX, out=EDI, player=AL)

    // The pads (input/menuinput.cpp, 0x18110-0x182D5) and the rumble output (input/padassignment.cpp, 0x21B40).
    bool  ResetMenus();                                 // 0x00018110 (this=EDX)
    void  Update();                                     // 0x00018170 (this=EAX), per frame
    float IdleTime(char player);                        // 0x000181C0 time since the last input
    void  MarkActive(char player);                      // 0x00018210
    void  StopRumble();                                 // 0x00018250 (this=EAX)
    bool  BlackButtonPressed();                               // 0x00018280 the Black button of player 0's pads
    void  OutputRumble();                               // 0x00021B40 (this=EDI)
    void  ReleasePlayers();                             // 0x00021920 (this=EDI)
    void  ReleasePlayer(char player);                   // 0x000219C0 (this=EDI, player=BL)
    void  Poll();                                       // 0x00021A50 (this=EDI), tail-calls Update
    void  PollDevices();                                // 0x001B57E0 (this=EDI), in src/cg1/input/

    // Send one player's motor levels to their pad (inlined into 0x21920, 0x219C0, 0x21B40).
    __forceinline void SendRumble(int player)   // must be expanded everywhere
    {
        if (padAssigned[player] && UpdateRumble(player)) {
            int pad = padOfPlayer[player];
            if (devices[pad].connected) {
                devices[pad].SetLargeMotor(largeMotor[player] * 0.8f);
                devices[pad].SetSmallMotor(smallMotor[player] * 0.8f);
            }
        }
    }
    void  SetRumblePaused(bool on);                    // 0x001B57A0 (this=EDI, on=AL), in src/cg1/input/; true stops the motors of all pads

    bool CanRumble(char player, unsigned mask)
    {
        if (!rumbleOn[padOfPlayer[player]])
            return false;
        if (!(mask & 1))
            return false;
        return true;
    }

    bool UpdateRumble(char player);                                       // 0x00017C50
    // player is an int: the only caller (CalculateScoreForAir 0x196B57) sign-extends the racer's
    // index byte (movsx) to pass it.
    void Jolt(int type, int player, float amount, float time, float delay,
              float fade, unsigned mask);                                 // 0x00017EC0
    void JoltSmall(char player, float time, unsigned mask);               // 0x00017F00
    void JoltLarge(char player, float amount, float time, float fade,
                   unsigned mask);                                        // 0x00017F60
    void SetLargeHold(char player, float level, unsigned mask);           // 0x00017FF0
    bool Init();                                                          // 0x00018050 (this on the stack)

    // 0x000218A0 (app/discerror.cpp, this=ESI): forget every opened device, initialise the XDK's
    // device layer, reset the four pad devices and call Init.
    void InitDevices();
};

// The instance is CB3Game::input (g_game+0x706C, 0x004AE20C; include/game/b3game.h).
#define g_padDevices IN_OBJECT(g_game, 0x7104, CPadDevice (*)[kNumPads])  // 0x004AE2A4 (= g_game.input+0x98; addressed absolutely)

#define g_replayPlaying IN_OBJECT(g_world, 0x144333, bool *)  // 0x00752D33 a replay is being played: no rumble, no pause, no results at the end
#define g_timeStep IN_OBJECT(g_game, 0x705c, float *)  // 0x004AE1FC (frame time, seconds)

#endif
