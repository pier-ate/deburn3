// Harness driver for src/gamemodes/gamemodes_001.cpp. The targets are virtual (thiscall); the
// owners and states are constructed here so the vtables exist.
#include "common/conv.h"
#include "gamemodes/savestate.h"
#include "game/locks.h"
#include "frontend/menuflow.h"

// The real state-machine base (0x1B4170-0x1B42E0): Init is called out of line, Notify inlined.
#include "../../src/cg1/fs/statemachine.cpp"

class C_vt_003AAE00 : public CStateMachine
{
public:
    virtual void Init(int context, const CStateEntry *table, CStateClock *clock);
};
#define STATE(name) class name : public CState { public: virtual void OnMessage(int, int, int, int); int f[2]; }
STATE(C_vt_003AAE44); STATE(C_vt_003AAE40); STATE(C_vt_003AAE24); STATE(C_vt_003AAE20); STATE(C_vt_003AAE1C);

C_vt_003AAE00 g_saveFlowMasterObj;      // 0x003F9A30
CStateMachine g_saveFlowMaster;         // stands in for the same object (0x3F9A30)
CStateMachine g_saveFlow;               // 0x003F9BA0
// g_menuFlow (0x567170): plain storage under the CMenuFlow symbol (only its CStateMachine part is used).
__declspec(align(16)) char g_menuFlowStorage[0x4000];
#pragma comment(linker, "/ALTERNATENAME:?g_menuFlow@@3VCMenuFlow@@A=?g_menuFlowStorage@@3PADA")
CSaveDevice   g_saveDevice;             // 0x004D13C0
int           g_saveSpaceNeeded;        // 0x0044CB14
C_vt_003AAE44 g_s44; C_vt_003AAE40 g_s40; C_vt_003AAE24 g_s24; C_vt_003AAE20 g_s20; C_vt_003AAE1C g_s1c;
void *volatile harness_escape[] = { &g_saveDevice, &g_saveFlow, &g_saveFlowMaster, &g_saveFlowMasterObj, g_menuFlowStorage };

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
        g_saveFlowMasterObj.Init((int)&g_saveFlow, 0, 0);
        return;
    }
    s->OnMessage(msg, 0, a, 0);
}
