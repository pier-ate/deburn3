// Stand-in callees for src/app/discerror.cpp.
#include <string.h>
#include "game/input.h"
#include "common/conv.h"

static void (*volatile g_clob)();

// 0x363D8A XInitDevices (XAPI, stdcall, outside LTCG): a naked stub, so LTCG assumes the standard
// stdcall clobbers (EAX/ECX/EDX).
extern "C" __declspec(naked) VOID WINAPI XInitDevices(DWORD dwPreallocTypeCount, PXDEVICE_PREALLOC_TYPE pPreallocTypes)
{
    __asm
    {
        xor     eax, eax
        ret     8
    }
}

// 0x1B5000 CXInputPad::Init (this=EDX): the matched body of src/cg1/input/pad.cpp.
void CXInputPad::Init()
{
    m_connected = false;
    for (int i = 0; i < kPadNumButtons; i++) {
        m_wasDown[i] = false;
        m_isDown[i] = false;
        m_value[i] = 0.0f;
    }
    memset(&m_feedback, 0, 0x46);
    m_pressThreshold = 0.2f;
    m_buttonMax = 0.95f;
    m_buttonMin = 0.05f;
    m_triggerMax = 0.9f;
    m_triggerMin = 0.1f;
    m_stickMax = 0.9f;
    m_stickDeadZone = 0.2f;
    m_ports = 0;
    m_port = -1;
    m_type = 2;
}

// 0x18050 CInput::Init (this on the stack, ret 4)
bool CInput::Init()
{
    CONV_STACK_THIS();
    g_clob();
    acceptPad = false;
    return true;
}

// 0x18110 CInput::ResetMenus (this=EDX): the matched body of src/game/game_006.cpp (a call-free
// stand-in let LTCG pick ESI or EBX for `this`).
bool CInput::ResetMenus()
{
    for (char i = 0; i < kNumPads; i++) {
        CMenuInput &menu = pads[i].menu;
        menu.x = 0.0f;
        menu.y = 0.0f;
        for (char r = 0; r < kMenuNumRepeats; r++) {
            menu.rep[r].pressed = 0;
            menu.rep[r].held = 0;
            menu.rep[r].last = 1.0f;
            menu.rep[r].timer = 0.0f;
        }
    }
    return true;
}
