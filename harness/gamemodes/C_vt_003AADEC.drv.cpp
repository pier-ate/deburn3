// Harness driver for src/gamemodes/C_vt_003AADEC.cpp.
#include "common/conv.h"
#include "gamemodes/savestate.h"

// The real state-machine base (0x1B4170-0x1B42E0) so that Notify can be inlined like in the game.
#include "../../src/cg1/fs/statemachine.cpp"

CStateMachine g_saveFlow;
CSaveDevice   g_saveDevice;             // its m_error (+0xC00) was g_saveMode
void *volatile harness_escape[] = { &g_saveDevice, &g_saveFlow };

void CStateMachine::Update() {}

// 0x1B4CF0 stand-in: this=ECX, mode=EAX (switch on it first), outSize on the stack, ret 4;
// keeps this in ESI and uses EDI.
int CSaveDevice::Poll(int mode, DWORD *outSize)
{
    CONV_STACK(outSize);
    int r;
    switch (mode) {
    case 0:
        r = m_current->m_state;
        if (outSize)
            *outSize = m_current->m_size;
        break;
    case 1:
        r = m_current->m_error;
        break;
    default:
        m_current->m_error = SAVEERR_FAILED;
        r = SAVESTATE_ERROR;
        break;
    }
    m_state = r;
    return r;
}

C_vt_003AADEC g_saveState;              // 0x003F9AE0
int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(CState *state, int msg)
{
    state->OnMessage(msg, 0, 0, 0);
    g_sink++;
}
