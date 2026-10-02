// Stand-ins: game_006's set (UpdateRumble, motors, menu update) plus the device vtable,
// PollDevices and CInput::Update (game_006, matched) and its callees.
#include "../game/game_006.standins.cpp"

class CInput;
class CPadDeviceVt
{
public:
    virtual void V00();
    virtual void Update();
    virtual void EnableRumble(bool on);
    virtual void Open(CInput *input, int port);
    virtual void Close();
    int m_type;
};
void CPadDeviceVt::V00() { g_fp(); }
void CPadDeviceVt::Update() { g_fp2(); }
void CPadDeviceVt::EnableRumble(bool on) { g_sinkA = on; }
void CPadDeviceVt::Open(CInput *input, int port) { g_sinkB = port; }
void CPadDeviceVt::Close() { g_sinkC = 1; }
CPadDeviceVt g_devVt;

// 0x1B57E0: this=EDI, preserved.
void CInput::PollDevices()
{
    g_fp3();
    g_sinkD = numActive;
    g_fp3();
    g_sinkE = active[1] != 0;
}
