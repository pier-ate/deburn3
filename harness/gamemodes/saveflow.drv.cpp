// Harness driver for src/gamemodes/saveflow.cpp. The targets are virtual (thiscall); the
// owners and states are constructed here so the vtables exist.
#include "common/conv.h"
#include "gamemodes/savestate.h"
#include "game/savegame.h"
#include "game/memoryblock.h"
#include "frontend/menuflow.h"

// The real state-machine base (0x1B4170-0x1B42E0): Init is called out of line, Notify inlined.
#include "../../src/cg1/fs/statemachine.cpp"

#define STATE(name) class name : public CState { public: virtual void OnMessage(int, int, int, int); int f[2]; }
STATE(CB3MCMasterIdleState); STATE(CB3MCMasterPreSaveCheckState); STATE(CB3MCMasterSavingState); STATE(CB3MCMasterLoadingState); STATE(CB3MCMasterBootCheckState);

CB3MemCardSlaveFSM g_saveFlowMasterObj;      // 0x003F9A30
CStateMachine g_memCardSlave;         // stands in for the same object (0x3F9A30)
CStateMachine g_memCardMaster;               // 0x003F9BA0
// g_menuFlow (0x567170): plain storage under the CB3MenuFlowFSM symbol (only its CStateMachine part is used).
__declspec(align(16)) char g_menuFlowStorage[0x4000];
#pragma comment(linker, "/ALTERNATENAME:?g_menuFlow@@3VCB3MenuFlowFSM@@A=?g_menuFlowStorage@@3PADA")
CSaveJob      g_saveJob;                // 0x0044CAA8
CB3MCMasterIdleState g_s44;CB3MCMasterPreSaveCheckState g_s40; CB3MCMasterSavingState g_s24; CB3MCMasterLoadingState g_s20; CB3MCMasterBootCheckState g_s1c;
void *volatile harness_escape[] = { &g_saveDevice, &g_memCardMaster, &g_memCardSlave, &g_saveFlowMasterObj, g_menuFlowStorage };

static void (*volatile g_fp)();
volatile int g_sink;

void CStateMachine::Update() { g_fp(); }

// 0x146E0: this and id on the stack, arg in EDI, ret 0xC.
void CStateMachine::SetState(CgsID id, int arg)
{
    CONV_STACK_THIS();
    CONV_STACK(id);
    CState *next = FindState(id);
    if (m_current == next)
        return;
    OnLeave(next, arg);
    CState *prev = m_current;
    m_current = next;
    OnEnter(prev, arg);
}

// 0x1B4520: this in ECX, root in EAX.
int CSaveDevice::CountSaves(const char *root)
{
    g_sink = (int)root << (int)this;
    g_fp();
    return g_sink;
}

// 0x18B90: a on the stack, b in EDX (caller-pop). b is the second argument of a pinned
// __fastcall, which asks for EDX.
void __fastcall FastSink(int, int b) { g_sink = b; g_fp(); }
void *volatile harness_pin_fast = (void *)&FastSink;
void NotifyMenuFlow(int a, int b)
{
    CONV_STACK(a);
    FastSink(0, b);
    g_sink = a;
}

extern "C" __declspec(dllexport) void HarnessEntry(CState *s, int msg, int a)
{
    if (!s) {
        g_saveFlowMasterObj.Init((int)&g_memCardMaster, 0, 0);
        return;
    }
    s->OnMessage(msg, 0, a, 0);
}
