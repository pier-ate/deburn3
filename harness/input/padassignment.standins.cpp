// Stand-ins: game_006's set (UpdateRumble, motors, menu update) plus the device vtable,
// PollDevices and CInput::Update (game_006, matched) and its callees.
#include "menuinput.game_006_standins.cpp"
#include "cg1/xinputpad.h"

class CInput;
class CPadDeviceVt
{
public:
    virtual void ClearFeedback();
    virtual void Update();
    virtual void EnableRumble(bool on);
    virtual void Open(CInput *input, int port);
    virtual void Close();
    int m_type;
};
void CPadDeviceVt::ClearFeedback() { g_fp(); }
void CPadDeviceVt::Update() { g_fp2(); }
void CPadDeviceVt::EnableRumble(bool on) { g_sinkA = on; }
void CPadDeviceVt::Open(CInput *input, int port) { g_sinkB = port; }
void CPadDeviceVt::Close() { g_sinkC = 1; }
CPadDeviceVt g_devVt;

// 0x1B57E0: the game's real body (src/cg1/input/pad.cpp, MATCH): `this` on the stack, callee-pop (ret 4),
// pushed by Poll as `push edi` (esc386; the old g_fp3() stand-in took this=ESI and moved Poll's this to EAX).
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
