// Stand-in callees for src/app/discerror.cpp.
#include <string.h>
#include "game/input.h"
#include "common/conv.h"

static void (*volatile g_clob)();

// 0x363D8A XInitDevices (XAPI, stdcall, outside LTCG): a naked stub, so LTCG assumes the standard
// stdcall clobbers (EAX/ECX/EDX).
extern "C" __declspec(naked) long __stdcall XInitDevices(unsigned long dwPreallocTypeCount, void *pPreallocTypes)
{
    __asm
    {
        xor     eax, eax
        ret     8
    }
}

// 0x1B5000 CPadDevice::Reset (this=EDX): the matched body of CXInputPad::Init (src/cg1/input/pad.cpp)
// on the CPadDevice view.
struct CPadTuning
{
    char  pad00[0xB4];
    float pressThreshold, buttonMax, buttonMin, triggerMax, triggerMin, stickMax, stickDeadZone;
    char  feedback[0x118 - 0xD0];
    void *ports;
    int   port;
};
void CPadDevice::Reset()
{
    connected = false;
    for (int i = 0; i < kPadNumButtons; i++) {
        wasDown[i] = false;
        isDown[i] = false;
        value[i] = 0.0f;
    }
    CPadTuning *t = (CPadTuning *)this;
    memset(t->feedback, 0, 0x46);
    t->pressThreshold = 0.2f;
    t->buttonMax = 0.95f;
    t->buttonMin = 0.05f;
    t->triggerMax = 0.9f;
    t->triggerMin = 0.1f;
    t->stickMax = 0.9f;
    t->stickDeadZone = 0.2f;
    t->ports = 0;
    t->port = -1;
    *(int *)(pad00 + 4) = 2;
}

// 0x18050 CInput::Init (this on the stack, ret 4)
bool CInput::Init()
{
    CONV_STACK_THIS();
    g_clob();
    m_b38 = false;
    return true;
}

// 0x18110 CInput::ResetMenus (this=EDX)
bool CInput::ResetMenus()
{
    g_clob();
    m_b38 = true;
    return true;
}
