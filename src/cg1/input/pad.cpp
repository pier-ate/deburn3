// Xbox controller devices: XInput polling, analogue scaling and rumble output.
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/unitscale.h"
#include <string.h>
#include "cg1/xinputpad.h"
#include "game/input.h"
#include "core/rdataconst.h"

// The file's own constants, in the game's order.
// From here to the powers of ten they are not this file's by their use: the first number is read by intersection.cpp's
// triangle tests, the tables by unicode.cpp. The game's file with these constants may have been another one.
#include "cg1/unicode.h"
extern const float g_k3A6860 = 1e-8f;                    // 0x003A6860 the copy all code reads
extern const float g_k3A6864 = 1e-5f;                    // 0x003A6864 nothing reads it
extern const UTF8 kTrailingBytesForUTF8[256] = {         // 0x003A6868
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, 3,3,3,3,3,3,3,3,4,4,4,4,5,5,5,5
};
extern const unsigned long kOffsetsFromUTF8[6] = {       // 0x003A6968
    0x00000000UL, 0x00003080UL, 0x000E2080UL, 0x03C82080UL, 0xFA082080UL, 0x82082080UL
};
extern const UTF8 kFirstByteMark[7] = { 0x00, 0x00, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC };  // 0x003A6980
extern const float kPowersOfTen[10] = { 1.0f, 10.0f, 100.0f, 1e3f, 1e4f, 1e5f, 1e6f, 1e7f, 1e8f, 1e9f }; // 0x003A6988 (nothing reads it)
extern const char *const g_dvdRoot = "D:\\";             // 0x003A69B0 (nothing reads it)
// Init must read these numbers by name, and they must not be `extern`: other files' functions depend on both.
const float krPressThreshold = 0.2f;                     // 0x003A69B4
const float krButtonMaximum  = 0.95f;                    // 0x003A69B8
const float krButtonMinimum  = 0.05f;                    // 0x003A69BC
const float krTriggerMaximum = 0.9f;                     // 0x003A69C0
const float krTriggerMinimum = 0.1f;                     // 0x003A69C4
const float krStickMaximum   = 0.9f;
const float krStickDeadZone  = 0.2f;
// Names of the same numbers for other files. The linker drops a selectany object whose address nobody takes; carbody.cpp takes that of g_k3A69B4.
extern __declspec(selectany) const float g_k3A69B4 = 0.2f;
extern __declspec(selectany) const float g_k3A69B8 = 0.95f;
extern __declspec(selectany) const float g_k3A69BC = 0.05f;
extern __declspec(selectany) const float g_k3A69C0 = 0.9f;
extern __declspec(selectany) const float g_k3A69C4 = 0.1f;
extern const float g_k3A69D0 = 65535.0f;                 // 0x003A69D0

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants539(float r) { return r * krStickMaximum + r * krStickDeadZone; }

// FUNCTION: 0x001b5000
void CXInputPad::Init()
{
    m_connected = false;
    for (int i = 0; i < kXPadNumValues; i++) {
        m_wasDown[i] = false;
        m_isDown[i] = false;
        m_value[i] = 0.0f;
    }
    memset(&m_feedback, 0, sizeof(m_feedback));
    m_pressThreshold = krPressThreshold;
    m_buttonMax = krButtonMaximum;
    m_buttonMin = krButtonMinimum;
    m_triggerMax = krTriggerMaximum;
    m_triggerMin = krTriggerMinimum;
    m_stickMax = krStickMaximum;
    m_stickDeadZone = krStickDeadZone;
    m_ports = NULL;
    m_port = -1;
    m_type = 2;
}

// FUNCTION: 0x001b50c0
// 0 to 1. Does nothing while the last command to the motors is still on its way.
void CXInputPad::SetLargeMotor(float speed)
{
    if (m_connected && m_feedback.Header.dwStatus != ERROR_IO_PENDING) {
        HANDLE handle = m_ports[m_port].m_handle;
        m_feedback.Rumble.wLeftMotorSpeed = (WORD)(speed * 65535.0f);
        XInputSetState(handle, &m_feedback);
    }
}

// FUNCTION: 0x001b5120
void CXInputPad::SetSmallMotor(float speed)
{
    if (m_connected && m_feedback.Header.dwStatus != ERROR_IO_PENDING) {
        HANDLE handle = m_ports[m_port].m_handle;
        m_feedback.Rumble.wRightMotorSpeed = (WORD)(speed * 65535.0f);
        XInputSetState(handle, &m_feedback);
    }
}

// FUNCTION: 0x001b5180
// Reads the port's last XInput state into the value slots and updates the pressed flags: a button is down above 0.2. The right trigger,
// slot 23, gets no flag; only its value is used. The numbers without a name are the halves of the sticks' axes as buttons: 4 to 7
// left stick up, down, left, right, 8 to 11 the right stick.
void CXInputPad::Update()
{
    if (m_ports) {
        m_connected = m_ports[m_port].m_state == kXPadInserted;
        if (m_connected) {
            const XINPUT_GAMEPAD &pad = m_ports[m_port].m_input.Gamepad;
            if (pad.wButtons & XINPUT_GAMEPAD_DPAD_UP)
                m_value[kPadUp] = 1.0f;
            else
                m_value[kPadUp] = 0.0f;
            if (pad.wButtons & XINPUT_GAMEPAD_DPAD_DOWN)
                m_value[kPadDown] = 1.0f;
            else
                m_value[kPadDown] = 0.0f;
            if (pad.wButtons & XINPUT_GAMEPAD_DPAD_LEFT)
                m_value[kPadLeft] = 1.0f;
            else
                m_value[kPadLeft] = 0.0f;
            if (pad.wButtons & XINPUT_GAMEPAD_DPAD_RIGHT)
                m_value[kPadRight] = 1.0f;
            else
                m_value[kPadRight] = 0.0f;
            if (pad.wButtons & XINPUT_GAMEPAD_START)
                m_value[kPadStart] = 1.0f;
            else
                m_value[kPadStart] = 0.0f;
            if (pad.wButtons & XINPUT_GAMEPAD_BACK)
                m_value[kPadBack] = 1.0f;
            else
                m_value[kPadBack] = 0.0f;
            if (pad.wButtons & XINPUT_GAMEPAD_LEFT_THUMB)
                m_value[kPadLeftThumb] = 1.0f;
            else
                m_value[kPadLeftThumb] = 0.0f;
            if (pad.wButtons & XINPUT_GAMEPAD_RIGHT_THUMB)
                m_value[kPadRightThumb] = 1.0f;
            else
                m_value[kPadRightThumb] = 0.0f;

            m_value[kPadA] = ButtonValue(pad.bAnalogButtons[XINPUT_GAMEPAD_A], m_buttonMax, m_buttonMin);
            m_value[kPadB] = ButtonValue(pad.bAnalogButtons[XINPUT_GAMEPAD_B], m_buttonMax, m_buttonMin);
            m_value[kPadX] = ButtonValue(pad.bAnalogButtons[XINPUT_GAMEPAD_X], m_buttonMax, m_buttonMin);
            m_value[kPadY] = ButtonValue(pad.bAnalogButtons[XINPUT_GAMEPAD_Y], m_buttonMax, m_buttonMin);
            m_value[kPadBlack] = ButtonValue(pad.bAnalogButtons[XINPUT_GAMEPAD_BLACK], m_buttonMax, m_buttonMin);
            m_value[kPadWhite] = ButtonValue(pad.bAnalogButtons[XINPUT_GAMEPAD_WHITE], m_buttonMax, m_buttonMin);
            m_value[kPadLeftTrigger] = ButtonValue(pad.bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER], m_triggerMax, m_triggerMin);
            m_value[kPadRightTrigger] = ButtonValue(pad.bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER], m_triggerMax, m_triggerMin);

            float axis;
            if (pad.sThumbLY > 0) {
                axis = StickValue(pad.sThumbLY * (1.0f / 32767.0f));
                m_value[4] = axis;
                m_value[5] = 0.0f;
            } else {
                axis = StickValue(pad.sThumbLY * (1.0f / 32768.0f));
                m_value[4] = 0.0f;
                m_value[5] = 0.0f - axis;
            }
            m_value[kPadLeftStickY] = axis;

            if (pad.sThumbLX > 0) {
                axis = StickValue(pad.sThumbLX * (1.0f / 32767.0f));
                m_value[7] = axis;
                m_value[6] = 0.0f;
            } else {
                axis = StickValue(pad.sThumbLX * (1.0f / 32768.0f));
                m_value[7] = 0.0f;
                m_value[6] = 0.0f - axis;
            }
            m_value[kPadLeftStickX] = axis;

            if (pad.sThumbRY > 0) {
                axis = StickValue(pad.sThumbRY * (1.0f / 32767.0f));
                m_value[8] = axis;
                m_value[9] = 0.0f;
            } else {
                axis = StickValue(pad.sThumbRY * (1.0f / 32768.0f));
                m_value[8] = 0.0f;
                m_value[9] = 0.0f - axis;
            }
            m_value[kPadRightStickY] = axis;

            float left;
            if (pad.sThumbRX > 0) {
                axis = StickValue(pad.sThumbRX * (1.0f / 32767.0f));
                m_value[11] = axis;
                left = 0.0f;
            } else {
                axis = StickValue(pad.sThumbRX * (1.0f / 32768.0f));
                m_value[11] = 0.0f;
                left = 0.0f - axis;
            }
            m_value[kPadRightStickX] = axis;
            m_value[10] = left;

            for (int i = 0; i < kXPadNumButtons; i++) {
                m_wasDown[i] = m_isDown[i];
                if (m_value[i] > m_pressThreshold)
                    m_isDown[i] = true;
                else
                    m_isDown[i] = false;
            }
        }
    }
}

// FUNCTION: 0x001b5650
// Stops both motors if `stop`. Only for a pause, through CInput::SetRumblePaused.
void CXInputPad::StopMotors(bool stop)
{
    if (m_connected) {
        HANDLE handle = m_ports[m_port].m_handle;
        if (stop) {
            memset(&m_feedback, 0, sizeof(m_feedback));
            XInputSetState(handle, &m_feedback);
        }
    }
}

// FUNCTION: 0x001b56a0
// The port that this object reads from now on; `ports` is CInput's table of the four. CInput::Poll calls it for a new controller.
bool CXInputPad::Attach(SPadPort *ports, int port)
{
    bool valid = ports != NULL;
    bool inRange;
    if (port >= 0 && port < kXPadNumPorts)
        inRange = true;
    else
        inRange = false;
    if (valid && inRange) {
        m_ports = ports;
        m_port = port;
        return true;
    }
    return false;
}

// FUNCTION: 0x001b56e0
void CXInputPad::Detach()
{
    if (m_ports) {
        m_port = -1;
        m_ports = NULL;
    }
}

// FUNCTION: 0x001b5700
// A stick axis (-1..1) with the dead zone removed and rescaled up to the saturation level.
float CXInputPad::StickValue(float axis)
{
    float scaled;
    if (axis > 0.0f) {
        if (axis > m_stickMax)
            axis = m_stickMax;
        axis -= m_stickDeadZone;
        if (0.0f > axis)
            scaled = 0.0f;
        else
            scaled = (1.0f / (m_stickMax - m_stickDeadZone)) * axis;
    } else {
        float lowest = 0.0f - m_stickMax;
        if (lowest > axis)
            axis = lowest;
        float beyond = m_stickDeadZone + axis;
        if (beyond > 0.0f)
            scaled = 0.0f;
        else
            scaled = (1.0f / (m_stickMax - m_stickDeadZone)) * beyond;
    }
    return scaled;
}

// FUNCTION: 0x001b5780
void CXInputPad::ClearFeedback()
{
    memset(&m_feedback, 0, sizeof(m_feedback));
}

// FUNCTION: 0x001b57a0
// True, at the beginning of a pause, stops the motors of all pads; false, at its end, only takes the note `rumblePaused` back
// (CB3Game::UpdatePreSimulation). What keeps the motors off during the pause is CInput::rumbleOff, which the callers set beside this.
void CInput::SetRumblePaused(bool on)
{
    if (on != rumblePaused) {
        rumblePaused = on;
        for (int i = 0; i < kNumPads; i++) {
            if (active[i])
                reinterpret_cast<CXInputPad *>(active[i])->StopMotors(rumblePaused);
        }
    }
}

// FUNCTION: 0x001b57e0
// The first half of CInput::Poll: opens and closes the ports as controllers are inserted and removed, and reads every open one. The
// pads take their values from here in Update.
void CInput::PollDevices()
{
    DWORD inserted, removed;
    XGetDeviceChanges(XDEVICE_TYPE_GAMEPAD, &inserted, &removed);
    SPadPort *port = reinterpret_cast<SPadPort *>(ports);
    for (int i = 0; i < kNumPads; i++, port++) {
        DWORD bit = 1 << i;
        if (removed & bit) {
            if (port->m_handle) {
                XInputClose(port->m_handle);
                port->m_handle = NULL;
            }
            port->m_state = 0;
        }
        if (inserted & bit) {
            port->m_handle = XInputOpen(XDEVICE_TYPE_GAMEPAD, i, XDEVICE_NO_SLOT, NULL);
            if (port->m_handle)
                port->m_state = kXPadInserted;
        }
        if (port->m_handle)
            XInputGetState(port->m_handle, &port->m_input);
    }
}
