// Harness driver for src/profile/profiles.cpp: call sites shaped like the originals.
#include "game/b3game.h"
#include "game/savegame.h"
#include "net/netsession_min.h"
#include "gamemodes/savestate.h"
#include <xtl.h>
#include "common/pin.h"
#include "cg1/statemachine.h"
#include "common/conv.h"

CB3Game g_game;                        // 0x004A71A0 (input at +0x706C = 0x004AE20C)
volatile int g_sink;
CB3MCSlaveCheckForCardState g_vt_3AADFC;         // keeps the vtable (slot 0 = 0x21D60) alive
CNullState g_vt_3AAE18;
CB3MCSlaveExistingDataSizeCheckState g_vt_3AADF8;         // keeps the vtable (slot 0 = 0x21EB0) alive
CSaveJob g_saveJob;         // keeps the vtable (slot 0 = 0x21D50) alive

// 0x18250 StopRumble: mov edi,eax; ...; call 0x21b40; pop edi; ret
void StopRumbleLike(CInput *in)
{
    in->stop[0] = true;
    in->OutputRumble();
}
extern const char *g_slotDefaultName;
extern char g_slotNameBuf[64];
extern const char *g_slotNames[3];
char *g_slotData = (char *)&g_saveGame;          // q31x: app/oneplayerstage.cpp
extern "C" char g_menuFlowStorage[0x970];         // g_menuFlow (m_current is the old g_netEventSink, esc132)
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
const char *g_nm;
CSaveJob g_job;
static void (*volatile g_fpS)();
DWORD WINAPI XGetDiskClusterSizeA(LPCSTR p)
{
    const void *volatile esc = p;
    (void)esc;
    g_fpS();
    return 16384 + p[1];
}
PIN_FUNC(XGetDiskClusterSizeA);
void CSaveJob::Init()
{
    m_slot = 3;
    g_fpS();
    m_block = 0;
    m_blocksEnd = (SSaveBlock *)m_bytes;
    m_maxSize = 0;
}

// The real state-machine base (0x1B4170-0x1B42E0): Notify is a real call, g_memCardMaster its object.
#include "../../src/cg1/fs/statemachine.cpp"
CStateMachine g_memCardMaster;
void CStateMachine::Update() {}
// 0x1B45E0 stand-in: this and name on the stack, ret 8.
BOOL CSaveDevice::FindSave(const char *name)
{
    CONV_STACK_THIS();
    CONV_STACK(name);
    const void *volatile esc = name;
    (void)esc;
    g_fpS();
    return m_state != 0;
}
// 0x1B4CF0 stand-in: this=ECX, mode=EAX (switch on it first), outSize on the stack, ret 4.
int CSaveDevice::Poll(int mode, DWORD *outSize)
{
    // outSize stays on the stack by use (stored once, after a call), not by taking its address:
    // CONV_STACK/asm make the pointer look captured, which stops the callers' tail calls (0x21D60).
    int r;
    switch (mode) {
    case 0:
        r = m_current->m_state;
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
    g_fpS();                        // the real Poll calls out (clobbers ECX): callers reload it (0x22121)
    *outSize = r;                   // compiled only, never run (Poll(1, 0) would write through null)
    return r;
}
void *volatile g_flowEscape[] = { &g_memCardMaster, &g_saveDevice };

#include "profiles_save.inc"
CB3MCSlaveSavingState g_vt_3AADF4;         // keeps the vtable (slot 0 = 0x22040) alive
CB3MCSlaveLoadingState g_vt_3AADF0;         // keeps the vtable (slot 0 = 0x222C0) alive

CSaveDevice *volatile g_devOther;
CSaveGame *volatile g_gameOther;
const unsigned short *g_wname;
char *CopySlotName(const char **name);
void *volatile g_profEscape[] = { &g_slotDefaultName, &g_slotData, &g_job, &g_saveJob };

extern "C" __declspec(dllexport) void HarnessEntry(CInput *in, int x)
{
    StopRumbleLike(in);
    g_sink = x;
    g_game.input.OutputRumble();
    g_sink = (int)CopySlotName(&g_nm);
    g_job.StartSlot(x, g_wname, 1);
    g_job.Setup();
    g_vt_3AADFC.CB3MCSlaveCheckForCardState::OnMessage(x, 0, 0, 0);
    g_vt_3AADF8.CB3MCSlaveExistingDataSizeCheckState::OnMessage(x, 0, 0, 0);
    // other devices, so LTCG cannot fold g_saveDevice into the stand-ins (the game passes this)
    g_sink = g_devOther->Close() + g_devOther->Read(g_slotData, x, x) + g_devOther->Write(g_slotData, x, x)
           + g_devOther->CreateSave(g_nm, 3) + g_gameOther->Validate(x);
    g_gameOther->Load(x);
    g_vt_3AADF4.CB3MCSlaveSavingState::OnMessage(x, 0, 0, x);
    g_vt_3AADF0.CB3MCSlaveLoadingState::OnMessage(x, 0, 0, 0);
}
