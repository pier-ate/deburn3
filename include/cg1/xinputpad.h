// The Xbox controller: reads it, and runs its rumble motors (src/cg1/input/pad.cpp; vtable 0x3A9B04).
//
// CXInputPad is the full view of game/input.h's CPadDevice: the same object (four of them in
// CInput at +0x98, stride 0x120), with its vtable, tuning values, XInput feedback block and the
// port it reads. pad.cpp casts between the two views.
//
// Value slots (CPadDevice::value): 0-3 d-pad up/down/left/right, 4/5 left stick up/down,
// 6/7 left stick left/right, 8/9 right stick up/down, 10/11 right stick left/right, 12-15
// start/back/left thumb/right thumb, 16-21 the analogue buttons A/B/X/Y/black/white, 22/23 the
// left/right triggers, 24-27 the signed stick axes (LX, LY, RX, RY).
#ifndef CG1_XINPUTPAD_H
#define CG1_XINPUTPAD_H

#include <xtl.h>

enum
{
    kXPadNumValues  = 28,
    kXPadNumButtons = 23,               // the slots that get a pressed flag: all buttons but the right trigger (23)
    kXPadNumPorts   = 4,
    kXPadInserted   = 2,                // SPadPort::m_state, else 0
};

// One controller port in CInput (+0x00, stride 0x20): the open device and its last state.
struct SPadPort
{
    int          m_state;               // +0x00 kXPadInserted while a device is open
    HANDLE       m_handle;              // +0x04 XInputOpen handle
    XINPUT_STATE m_input;               // +0x08 XInputGetState result
};
typedef char CheckSize_SPadPort[sizeof(SPadPort) == 0x20 ? 1 : -1];

// One of the four controllers. The object stays when the controller is pulled out; Attach and Detach give and take its port.
class CXInputPad
{
public:
    virtual void ClearFeedback();               // 0x001B5780 slot 0
    virtual void Update();                      // 0x001B5180 slot 1
    virtual void ResetRumble(bool reset);       // 0x001B5650 slot 2: true stops both motors, false does nothing
    virtual bool Attach(SPadPort *ports, int port);    // 0x001B56A0 slot 3
    virtual void Detach();                      // 0x001B56E0 slot 4

    void  Init();                               // 0x001B5000 (this=EDX)
    void  SetLargeMotor(float speed);           // 0x001B50C0 (this=ESI, ret 4)
    void  SetSmallMotor(float speed);           // 0x001B5120 (this=ESI, ret 4)
    float StickValue(float v);                  // 0x001B5700 (this=EAX, v=XMM0)

    // An analogue button (0..255) as 0..1 between the dead zone and the saturation level.
    float ButtonValue(BYTE b, const float &max, const float &min)
    {
        float v = b * (1.0f / 255.0f);
        if (v > max)
            v = max;
        v -= min;
        float r;
        if (0.0f > v)
            r = 0.0f;
        else
            r = (1.0f / (max - min)) * v;
        return r;
    }

    int           m_type;                       // +0x004 always 2, compared with SPadPort::m_state by CInput::Poll
    bool          m_connected;                  // +0x008
    bool          m_wasDown[kXPadNumValues];    // +0x009 at the last Update
    bool          m_isDown[kXPadNumValues];     // +0x025
    float         m_value[kXPadNumValues];      // +0x044 0 to 1, the stick axes -1 to 1, up and right positive
    float         m_pressThreshold;             // +0x0B4 value above which a slot is "down"
    float         m_buttonMax;                  // +0x0B8 analogue buttons: from this level on 1, up to m_buttonMin 0. The same for the next two pairs
    float         m_buttonMin;                  // +0x0BC
    float         m_triggerMax;                 // +0x0C0
    float         m_triggerMin;                 // +0x0C4
    float         m_stickMax;                   // +0x0C8
    float         m_stickDeadZone;              // +0x0CC
    XINPUT_FEEDBACK m_feedback;                 // +0x0D0 (motor speeds at +0x112/+0x114)
    SPadPort     *m_ports;                      // +0x118 CInput's port table
    int           m_port;                       // +0x11C -1 while detached
};
typedef char CheckSize_CXInputPad[sizeof(CXInputPad) == 0x120 ? 1 : -1];

#endif
