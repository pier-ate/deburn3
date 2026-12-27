// XDK XInput stand-ins for the real PollDevices body (padassignment.standins.cpp): library code is outside LTCG in
// the game, so these are native (no /GL) stdcall functions, as the XDK's.
#include "cg1/xinputpad.h"

extern "C" volatile int g_xinSink;
volatile int g_xinSink;
XPP_DEVICE_TYPE XDEVICE_TYPE_GAMEPAD_TABLE;
BOOL WINAPI XGetDeviceChanges(PXPP_DEVICE_TYPE t, PDWORD ins, PDWORD rem)
{ *ins = g_xinSink; *rem = g_xinSink + (int)t; return TRUE; }
HANDLE WINAPI XInputOpen(PXPP_DEVICE_TYPE t, DWORD port, DWORD slot, PXINPUT_POLLING_PARAMETERS p)
{ return (HANDLE)(port + slot + g_xinSink + (int)t + (int)p); }
VOID WINAPI XInputClose(HANDLE h) { g_xinSink += (int)h; }
DWORD WINAPI XInputGetState(HANDLE h, PXINPUT_STATE s) { s->dwPacketNumber = (DWORD)h; return 0; }
