// PC port: Xbox XInput (XPP device enumeration and gamepads): $B3_PADS gamepads present (0..4, default 1), their
// state from the host (port/platform/window.cpp: SDL3 gamepads, the keyboard on pad 0, scripted $B3_INPUT).
// Xbox semantics: XGetDeviceChanges reports insertions as a port bit mask once, XInputOpen returns a handle per
// port, XInputGetState bumps dwPacketNumber only when the state changes.
#include <xtl.h>
#include <port/window.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern "C" XPP_DEVICE_TYPE XDEVICE_TYPE_GAMEPAD_TABLE = {};

namespace {
struct Pad {
    bool open;
    XINPUT_STATE state;
};
Pad s_pads[4];
DWORD s_present, s_reported;

DWORD PresentMask()
{
    const char *e = getenv("B3_PADS");
    int n = e ? atoi(e) : 1;
    if (n < 0) n = 0;
    if (n > 4) n = 4;
    return (1u << n) - 1;
}

// the port's pad source: the host's keyboard / gamepads / scripted input (port/platform/window.cpp)
void ReadPad(DWORD port, XINPUT_GAMEPAD *pad)
{
    PortPadState s;
    PortPadRead(port, &s);
    pad->wButtons = s.buttons;
    memcpy(pad->bAnalogButtons, s.analog, sizeof pad->bAnalogButtons);
    pad->sThumbLX = s.thumbLX;
    pad->sThumbLY = s.thumbLY;
    pad->sThumbRX = s.thumbRX;
    pad->sThumbRY = s.thumbRY;
}
}

extern "C" VOID WINAPI XInitDevices(DWORD, PXDEVICE_PREALLOC_TYPE)
{
    s_present = PresentMask();
    s_reported = 0;
}

extern "C" BOOL WINAPI XGetDeviceChanges(PXPP_DEVICE_TYPE type, PDWORD insertions, PDWORD removals)
{
    *insertions = *removals = 0;
    if (type != XDEVICE_TYPE_GAMEPAD)
        return FALSE;
    DWORD ins = s_present & ~s_reported;
    s_reported |= ins;
    *insertions = ins;
    return ins != 0;
}

extern "C" DWORD WINAPI XGetDevices(PXPP_DEVICE_TYPE type)
{
    return type == XDEVICE_TYPE_GAMEPAD ? s_present : 0;
}

extern "C" HANDLE WINAPI XInputOpen(PXPP_DEVICE_TYPE type, DWORD port, DWORD, PXINPUT_POLLING_PARAMETERS)
{
    if (type != XDEVICE_TYPE_GAMEPAD || port >= 4 || !(s_present & (1u << port))) {
        SetLastError(ERROR_DEVICE_NOT_CONNECTED);
        return NULL;
    }
    s_pads[port].open = true;
    memset(&s_pads[port].state, 0, sizeof s_pads[port].state);
    return (HANDLE)(size_t)(0x100 + port);
}

static Pad *PadOf(HANDLE h)
{
    size_t v = (size_t)h;
    return v >= 0x100 && v < 0x104 && s_pads[v - 0x100].open ? &s_pads[v - 0x100] : 0;
}

extern "C" VOID WINAPI XInputClose(HANDLE h)
{
    if (Pad *p = PadOf(h))
        p->open = false;
}

extern "C" DWORD WINAPI XInputGetState(HANDLE h, PXINPUT_STATE state)
{
    Pad *p = PadOf(h);
    if (!p)
        return ERROR_DEVICE_NOT_CONNECTED;
    XINPUT_GAMEPAD g;
    ReadPad((DWORD)((size_t)h - 0x100), &g);
    if (memcmp(&g, &p->state.Gamepad, sizeof g) != 0) {
        p->state.Gamepad = g;
        p->state.dwPacketNumber++;
        if (getenv("B3_INPUTLOG"))
            fprintf(stderr, "b3port: pad %u: buttons 0x%04X A %u B %u start %u (frame %u)\n",
                    (unsigned)((size_t)h - 0x100), g.wButtons, g.bAnalogButtons[0], g.bAnalogButtons[1],
                    (g.wButtons & XINPUT_GAMEPAD_START) != 0, (unsigned)PortFrameNumber());
    }
    *state = p->state;
    return ERROR_SUCCESS;
}

extern "C" DWORD WINAPI XInputSetState(HANDLE h, PXINPUT_FEEDBACK feedback)
{
    if (!PadOf(h))
        return ERROR_DEVICE_NOT_CONNECTED;
    feedback->Header.dwStatus = ERROR_SUCCESS;   // rumble completes at once (no motors yet)
    if (feedback->Header.hEvent)
        SetEvent(feedback->Header.hEvent);
    return ERROR_IO_PENDING;
}

extern "C" DWORD WINAPI XInputPoll(HANDLE h) { return PadOf(h) ? ERROR_SUCCESS : ERROR_DEVICE_NOT_CONNECTED; }
