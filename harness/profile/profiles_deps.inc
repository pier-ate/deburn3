// Stand-ins for the externals profiles.cpp gained in p78_prof (save slots, net event sink, save
// flows), for harnesses that compile profiles.cpp in as a callee (game_006, input/padassignment).
// profiles' own driver defines these itself.
#include "game/savegame.h"
#include "net/netsession_min.h"
#include "profiles_save.inc"
const char *g_slotDefaultName = "slot";
char g_slotNameBuf[64];
const char *g_slotNames[3] = { "a", "b", "c" };
char g_slotDataBuf[4];
char *g_slotData = g_slotDataBuf;
extern "C" char g_menuFlowStorage[0x970];         // g_menuFlow (m_current is the old g_netEventSink, esc132)
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
int g_pdepArg;
static void (*volatile g_pdepFp)();
void ResetSaveFlows() { g_pdepFp(); }
void CSaveJob::Start(const unsigned short *name, int resetProfile, int slot)
{
    g_pdepArg = (int)name + resetProfile + slot + (int)this;
    g_pdepFp();
}
// Externals of CSaveJob::Setup (0x21C20).
#include "gamemodes/savestate.h"
#include <xtl.h>
#include "common/pin.h"
DWORD WINAPI XGetDiskClusterSizeA(LPCSTR p)
{
    const void *volatile esc = p;
    (void)esc;
    g_pdepFp();
    return 16384 + p[1];
}
PIN_FUNC(XGetDiskClusterSizeA);
// CSaveJob::Init (0x18650, this=ESI).
void CSaveJob::Init()
{
    m_slot = 3;
    g_pdepFp();
    m_60 = 0;
    m_5C = (void *)m_bytes;
    m_64 = 0;
}
// Externals of CB3MCSlaveCheckForCardState::OnMessage (0x21D60): the save-flow owner (real state-machine base,
// so Notify is a real call) and the device poll (this=ECX, mode=EAX, outSize on the stack, ret 4).
#include "../../src/cg1/fs/statemachine.cpp"
#include "common/conv.h"
CStateMachine g_memCardMaster;
void CStateMachine::Update() {}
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
// Externals of CB3MCSlaveExistingDataSizeCheckState::OnMessage (0x21EB0): the slot save job and CSaveDevice::FindSave (this and name on the stack, ret 8).
CSaveJob g_saveJob;
void *volatile g_pdepEscJob[] = { &g_saveJob };
BOOL CSaveDevice::FindSave(const char *name)
{
    CONV_STACK_THIS();
    CONV_STACK(name);
    const void *volatile esc = name;
    (void)esc;
    g_pdepFp();
    return m_state != 0;
}
