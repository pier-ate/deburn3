// Xbox controller devices: XInput polling, analogue scaling and rumble output,
// config/tu_split.csv tu 528 (0x1B5000-0x1B5880, including 0x1B57A0/0x1B57E0).
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/unitscale.h"
#include <string.h>
#include "cg1/xinputpad.h"
#include "game/input.h"
#include "core/rdataconst.h"

// The file's own constants, in the game's order (row 539 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
// (q37x) From here to the powers of ten they are not this file's by their use: the first number is read by math_001.cpp's triangle tests, the tables by
// unicode.cpp. The original's file may have been one of several of them (config/xcu/row_functions.csv gives row 539 the pad's functions, "low").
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
extern const float kPowersOfTen[10] = { 1.0f, 10.0f, 100.0f, 1e3f, 1e4f, 1e5f, 1e6f, 1e7f, 1e8f, 1e9f }; // 0x003A6988 (q27x: nothing reads it)
extern const char *const g_dvdRoot = "D:\\";             // 0x003A69B0 (q37x) nothing reads it
// (q37x) Init reads these numbers by name, so every other function of the program reads them here, as in the game. They must have internal linkage:
// the same reads of an `extern const float` move loads in about twenty functions of other files (p576, q28x).
const float krPressThreshold = 0.2f;                     // 0x003A69B4
const float krButtonMaximum  = 0.95f;                    // 0x003A69B8
const float krButtonMinimum  = 0.05f;                    // 0x003A69BC
const float krTriggerMaximum = 0.9f;                     // 0x003A69C0
const float krTriggerMinimum = 0.1f;                     // 0x003A69C4
const float krStickMaximum   = 0.9f;
const float krStickDeadZone  = 0.2f;
// Names of the same numbers for other files. The linker drops a selectany object whose address nobody takes; C_vt_003B1188.cpp takes that of g_k3A69B4.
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
void CXInputPad::SetLargeMotor(float speed)
{
    if (m_connected && m_feedback.Header.dwStatus != ERROR_IO_PENDING) {
        HANDLE h = m_ports[m_port].m_handle;
        m_feedback.Rumble.wLeftMotorSpeed = (WORD)(speed * 65535.0f);
        XInputSetState(h, &m_feedback);
    }
}

// FUNCTION: 0x001b5120
void CXInputPad::SetSmallMotor(float speed)
{
    if (m_connected && m_feedback.Header.dwStatus != ERROR_IO_PENDING) {
        HANDLE h = m_ports[m_port].m_handle;
        m_feedback.Rumble.wRightMotorSpeed = (WORD)(speed * 65535.0f);
        XInputSetState(h, &m_feedback);
    }
}

// FUNCTION: 0x001b5180
// Reads the port's last XInput state into the value slots and updates the pressed flags.
void CXInputPad::Update()
{
    if (m_ports) {
        m_connected = m_ports[m_port].m_state == kXPadInserted;
        if (m_connected) {
            const XINPUT_GAMEPAD &pad = m_ports[m_port].m_input.Gamepad;
            if (pad.wButtons & XINPUT_GAMEPAD_DPAD_UP)
                m_value[0] = 1.0f;
            else
                m_value[0] = 0.0f;
            if (pad.wButtons & XINPUT_GAMEPAD_DPAD_DOWN)
                m_value[1] = 1.0f;
            else
                m_value[1] = 0.0f;
            if (pad.wButtons & XINPUT_GAMEPAD_DPAD_LEFT)
                m_value[2] = 1.0f;
            else
                m_value[2] = 0.0f;
            if (pad.wButtons & XINPUT_GAMEPAD_DPAD_RIGHT)
                m_value[3] = 1.0f;
            else
                m_value[3] = 0.0f;
            if (pad.wButtons & XINPUT_GAMEPAD_START)
                m_value[12] = 1.0f;
            else
                m_value[12] = 0.0f;
            if (pad.wButtons & XINPUT_GAMEPAD_BACK)
                m_value[13] = 1.0f;
            else
                m_value[13] = 0.0f;
            if (pad.wButtons & XINPUT_GAMEPAD_LEFT_THUMB)
                m_value[14] = 1.0f;
            else
                m_value[14] = 0.0f;
            if (pad.wButtons & XINPUT_GAMEPAD_RIGHT_THUMB)
                m_value[15] = 1.0f;
            else
                m_value[15] = 0.0f;

            m_value[16] = ButtonValue(pad.bAnalogButtons[XINPUT_GAMEPAD_A], m_buttonMax, m_buttonMin);
            m_value[17] = ButtonValue(pad.bAnalogButtons[XINPUT_GAMEPAD_B], m_buttonMax, m_buttonMin);
            m_value[18] = ButtonValue(pad.bAnalogButtons[XINPUT_GAMEPAD_X], m_buttonMax, m_buttonMin);
            m_value[19] = ButtonValue(pad.bAnalogButtons[XINPUT_GAMEPAD_Y], m_buttonMax, m_buttonMin);
            m_value[20] = ButtonValue(pad.bAnalogButtons[XINPUT_GAMEPAD_BLACK], m_buttonMax, m_buttonMin);
            m_value[21] = ButtonValue(pad.bAnalogButtons[XINPUT_GAMEPAD_WHITE], m_buttonMax, m_buttonMin);
            m_value[22] = ButtonValue(pad.bAnalogButtons[XINPUT_GAMEPAD_LEFT_TRIGGER], m_triggerMax, m_triggerMin);
            m_value[23] = ButtonValue(pad.bAnalogButtons[XINPUT_GAMEPAD_RIGHT_TRIGGER], m_triggerMax, m_triggerMin);

            float v;
            if (pad.sThumbLY > 0) {
                v = StickValue(pad.sThumbLY * (1.0f / 32767.0f));
                m_value[4] = v;
                m_value[5] = 0.0f;
            } else {
                v = StickValue(pad.sThumbLY * (1.0f / 32768.0f));
                m_value[4] = 0.0f;
                m_value[5] = 0.0f - v;
            }
            m_value[25] = v;

            if (pad.sThumbLX > 0) {
                v = StickValue(pad.sThumbLX * (1.0f / 32767.0f));
                m_value[7] = v;
                m_value[6] = 0.0f;
            } else {
                v = StickValue(pad.sThumbLX * (1.0f / 32768.0f));
                m_value[7] = 0.0f;
                m_value[6] = 0.0f - v;
            }
            m_value[24] = v;

            if (pad.sThumbRY > 0) {
                v = StickValue(pad.sThumbRY * (1.0f / 32767.0f));
                m_value[8] = v;
                m_value[9] = 0.0f;
            } else {
                v = StickValue(pad.sThumbRY * (1.0f / 32768.0f));
                m_value[8] = 0.0f;
                m_value[9] = 0.0f - v;
            }
            m_value[27] = v;

            float neg;
            if (pad.sThumbRX > 0) {
                v = StickValue(pad.sThumbRX * (1.0f / 32767.0f));
                m_value[11] = v;
                neg = 0.0f;
            } else {
                v = StickValue(pad.sThumbRX * (1.0f / 32768.0f));
                m_value[11] = 0.0f;
                neg = 0.0f - v;
            }
            m_value[26] = v;
            m_value[10] = neg;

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
// Stops both motors (CInput::SetRumbleEnabled passes its new setting).
void CXInputPad::ResetRumble(bool reset)
{
    if (m_connected) {
        HANDLE h = m_ports[m_port].m_handle;
        if (reset) {
            memset(&m_feedback, 0, sizeof(m_feedback));
            XInputSetState(h, &m_feedback);
        }
    }
}

// FUNCTION: 0x001b56a0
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
float CXInputPad::StickValue(float v)
{
    float r;
    if (v > 0.0f) {
        if (v > m_stickMax)
            v = m_stickMax;
        v -= m_stickDeadZone;
        if (0.0f > v)
            r = 0.0f;
        else
            r = (1.0f / (m_stickMax - m_stickDeadZone)) * v;
    } else {
        float lo = 0.0f - m_stickMax;
        if (lo > v)
            v = lo;
        float t = m_stickDeadZone + v;
        if (t > 0.0f)
            r = 0.0f;
        else
            r = (1.0f / (m_stickMax - m_stickDeadZone)) * t;
    }
    return r;
}

// FUNCTION: 0x001b5780
void CXInputPad::ClearFeedback()
{
    memset(&m_feedback, 0, sizeof(m_feedback));
}

// FUNCTION: 0x001b57a0
void CInput::SetRumbleEnabled(bool on)
{
    if (on != rumbleEnabled) {
        rumbleEnabled = on;
        for (int i = 0; i < kNumPads; i++) {
            if (active[i])
                reinterpret_cast<CXInputPad *>(active[i])->ResetRumble(rumbleEnabled);
        }
    }
}

// FUNCTION: 0x001b57e0
// Opens and closes devices as they are inserted and removed, then reads every open one.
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
