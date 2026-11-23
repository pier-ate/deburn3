// PC-port shim: Xbox XInput / XPP declarations the game uses (Xbox layouts: game classes embed these structs at
// fixed offsets, e.g. CXInputPad +0x08 XINPUT_STATE, +0x0D0 XINPUT_FEEDBACK). Not the Windows XInput API.
#pragma once

#include <windows.h>

typedef struct _XINPUT_GAMEPAD {
    WORD wButtons;
    BYTE bAnalogButtons[8];
    SHORT sThumbLX, sThumbLY, sThumbRX, sThumbRY;
} XINPUT_GAMEPAD, *PXINPUT_GAMEPAD;

#define XINPUT_GAMEPAD_DPAD_UP 0x0001
#define XINPUT_GAMEPAD_DPAD_DOWN 0x0002
#define XINPUT_GAMEPAD_DPAD_LEFT 0x0004
#define XINPUT_GAMEPAD_DPAD_RIGHT 0x0008
#define XINPUT_GAMEPAD_START 0x0010
#define XINPUT_GAMEPAD_BACK 0x0020
#define XINPUT_GAMEPAD_LEFT_THUMB 0x0040
#define XINPUT_GAMEPAD_RIGHT_THUMB 0x0080
// indices into bAnalogButtons
#define XINPUT_GAMEPAD_A 0
#define XINPUT_GAMEPAD_B 1
#define XINPUT_GAMEPAD_X 2
#define XINPUT_GAMEPAD_Y 3
#define XINPUT_GAMEPAD_BLACK 4
#define XINPUT_GAMEPAD_WHITE 5
#define XINPUT_GAMEPAD_LEFT_TRIGGER 6
#define XINPUT_GAMEPAD_RIGHT_TRIGGER 7

typedef struct _XINPUT_STATE {
    DWORD dwPacketNumber;
    union { XINPUT_GAMEPAD Gamepad; };
} XINPUT_STATE, *PXINPUT_STATE;

typedef struct _XINPUT_RUMBLE { WORD wLeftMotorSpeed, wRightMotorSpeed; } XINPUT_RUMBLE, *PXINPUT_RUMBLE;

#define XINPUT_FEEDBACK_HEADER_INTERNAL_SIZE 58
typedef struct _XINPUT_FEEDBACK_HEADER {
    DWORD dwStatus;
    HANDLE hEvent;
    BYTE Reserved[XINPUT_FEEDBACK_HEADER_INTERNAL_SIZE];
} XINPUT_FEEDBACK_HEADER, *PXINPUT_FEEDBACK_HEADER;

typedef struct _XINPUT_FEEDBACK {
    XINPUT_FEEDBACK_HEADER Header;
    union { XINPUT_RUMBLE Rumble; };
} XINPUT_FEEDBACK, *PXINPUT_FEEDBACK;

typedef struct _XINPUT_POLLING_PARAMETERS {
    BYTE fAutoPoll : 1;
    BYTE fInterruptOut : 1;
    BYTE ReservedMBZ1 : 6;
    BYTE bInputInterval;
    BYTE bOutputInterval;
    BYTE ReservedMBZ2;
} XINPUT_POLLING_PARAMETERS, *PXINPUT_POLLING_PARAMETERS;

typedef struct _XPP_DEVICE_TYPE { ULONG Reserved[3]; } XPP_DEVICE_TYPE, *PXPP_DEVICE_TYPE;
extern "C" XPP_DEVICE_TYPE XDEVICE_TYPE_GAMEPAD_TABLE;
#define XDEVICE_TYPE_GAMEPAD (&XDEVICE_TYPE_GAMEPAD_TABLE)
#define XDEVICE_NO_SLOT 0

typedef struct _XDEVICE_PREALLOC_TYPE {
    PXPP_DEVICE_TYPE DeviceType;
    DWORD dwPreallocCount;
} XDEVICE_PREALLOC_TYPE, *PXDEVICE_PREALLOC_TYPE;

extern "C" {
VOID WINAPI XInitDevices(DWORD dwPreallocTypeCount, PXDEVICE_PREALLOC_TYPE PreallocTypes);
BOOL WINAPI XGetDeviceChanges(PXPP_DEVICE_TYPE DeviceType, PDWORD pdwInsertions, PDWORD pdwRemovals);
HANDLE WINAPI XInputOpen(PXPP_DEVICE_TYPE DeviceType, DWORD dwPort, DWORD dwSlot,
                         PXINPUT_POLLING_PARAMETERS pPollingParameters);
VOID WINAPI XInputClose(HANDLE hDevice);
DWORD WINAPI XInputGetState(HANDLE hDevice, PXINPUT_STATE pState);
DWORD WINAPI XInputSetState(HANDLE hDevice, PXINPUT_FEEDBACK pFeedback);
}
