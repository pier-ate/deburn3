// Harness driver for src/cg1/input/pad.cpp.
#include "core/inobject.h"
#include <string.h>
#include "cg1/xinputpad.h"
#include "game/input.h"
extern const float g_k3A69C4 = 0.1f;    // 0x003A69C4 (rdataconst.h)
extern const float g_k3A69B4 = 0.2f;    // 0x003A69B4
#include "common/pin.h"

// xapilib.lib is ordinary machine code: standard conventions; escape the pointers it is given.
typedef void (*Hook)();
volatile int g_sink;
static void Nop() { g_sink++; }
Hook volatile g_hook = Nop;
const void *volatile g_escape;
#define ESC(p) (g_escape = (const void *)(p))

XPP_DEVICE_TYPE XDEVICE_TYPE_GAMEPAD_TABLE;
BOOL WINAPI XGetDeviceChanges(PXPP_DEVICE_TYPE t, PDWORD ins, PDWORD rem)
{ ESC(t); ESC(ins); ESC(rem); g_hook(); *ins = g_sink; *rem = g_sink + 1; return TRUE; }
HANDLE WINAPI XInputOpen(PXPP_DEVICE_TYPE t, DWORD port, DWORD slot, PXINPUT_POLLING_PARAMETERS p)
{ ESC(t); ESC(p); g_hook(); return (HANDLE)(port + slot + g_sink); }
VOID WINAPI XInputClose(HANDLE h) { g_hook(); g_sink += (int)h; }
DWORD WINAPI XInputGetState(HANDLE h, PXINPUT_STATE s) { ESC(s); g_hook(); s->dwPacketNumber = (DWORD)h; return 0; }
DWORD WINAPI XInputSetState(HANDLE h, PXINPUT_FEEDBACK f) { ESC(f); g_hook(); return (DWORD)h + 2; }
PIN_FUNC(XGetDeviceChanges);
PIN_FUNC(XInputOpen);
PIN_FUNC(XInputClose);
PIN_FUNC(XInputGetState);
PIN_FUNC(XInputSetState);

static int (*volatile g_pick)();
#define g_input IN_OBJECT(g_game, 0x706c, CInput *)  // 0x004AE20C
CXInputPad g_pads[4];
float g_motor[2];

// 0x218C0: CInput set-up, this in ESI; each device's Init gets EDX = &devices[i].
extern "C" __declspec(dllexport) void HarnessInit(CInput *input)
{
    g_pick();
    reinterpret_cast<CXInputPad *>(&input->devices[0])->Init();
    reinterpret_cast<CXInputPad *>(&input->devices[1])->Init();
    reinterpret_cast<CXInputPad *>(&input->devices[2])->Init();
    reinterpret_cast<CXInputPad *>(&input->devices[3])->Init();
    g_pick();
}

// 0x21920 (SendRumble inlined): device in ESI, scaled motor speeds pushed.
extern "C" __declspec(dllexport) void HarnessRumble(int pad)
{
    CXInputPad *dev = &g_pads[pad];
    if (dev->m_connected) {
        dev->SetLargeMotor(g_motor[0] * 0.8f);
        dev->SetSmallMotor(g_motor[1] * 0.8f);
    }
}

// Virtual slots: called through the vtable.
extern "C" __declspec(dllexport) int HarnessVirtual(CXInputPad *pad, int which)
{
    switch (which) {
    case 0: pad->ClearFeedback(); break;
    case 1: pad->Update(); break;
    case 2: pad->ResetRumble(which != 0); break;
    case 3: return pad->Attach((SPadPort *)g_input.ports, which);
    case 4: pad->Detach(); break;
    }
    return 0;
}

// 0x164DE etc.: CInput in EDI, flag in AL; 0x21A57: PollDevices from Poll (this=EDI).
extern "C" __declspec(dllexport) void HarnessInput(char on)
{
    CInput *in = &g_input;
    g_pick();
    in->SetRumbleEnabled(on != 0);
    in->PollDevices();
    in->SetRumbleEnabled(false);
}
