// Harness driver for src/gamemodes/C_vt_003AAE48.cpp. The targets are virtual (thiscall); the
// objects are constructed here so the vtables exist. Stand-ins for the base status table.
#include "common/conv.h"
#include "gamemodes/savestate.h"
#include "game/statustable.h"
#include "game/locks.h"
#include "core/maths.h"
#include "../game/statustable_vstubs.h"

// The real state-machine base (0x1B4170-0x1B42E0).
#include "../../src/cg1/fs/statemachine.cpp"

static void (*volatile g_fp)();
static void (*volatile g_lib)(void *);
volatile int g_sink;

void CStateMachine::Update() { g_fp(); }
void CStateMachine::SetState(CgsID, int) { CONV_STACK_THIS(); g_fp(); }
extern "C" void __stdcall XPhysicalFree(void *address) { g_lib(address); }
void *volatile harness_pin_free = (void *)&XPhysicalFree;

// game/locks.cpp: CLock::TryAcquire (this=ECX, id=EDX) and the base virtuals.
int CLock::TryAcquire(int id)
{
    if (owner >= 0 && owner != id)
        return 0;
    if (busy != 0)
        return 0;
    busy = -1;
    return value;
}
void CStatusTable::Update() { if (m_modeHold > 0 && --m_modeHold == 0) mode = -1; }   // keeps ECX
int  CStatusTable::TryLock(int type, int index) { g_fp(); return m_rec014.size + type + index; }
void CStatusTable::SetDone(int type, int index) { g_fp(); m_rec014.busy = type + index; }
int  CStatusTable::GetValue(int type) { g_fp(); return m_rec014.size + type; }

class C_vt_003AAE28 : public CStateMachine
{
public:
    virtual void Init(int context, const CStateEntry *table, CStateClock *clock);
};
struct C_vt_003AAE48 : CStatusTable
{
    virtual void V00();
    virtual void V01();
    virtual void Update();
    virtual int  TryLock(int type, int index);
    virtual void SetDone(int type, int index);
    virtual int  GetValue(int type);
    int GetOwnerValue(int type, int index);
    CLock m_locks[6];
    void *m_buffers[3];
};

C_vt_003AAE28 g_saveFlowObj;
C_vt_003AAE48 g_status;                 // 0x003F9CC0

typedef int (C_vt_003AAE48::*PFN_Owner)(int, int);
PFN_Owner volatile harness_pin_owner = &C_vt_003AAE48::GetOwnerValue;

#pragma inline_depth(0)
float ClampTop(float x, float y) { return MinF(y, x); }
#pragma inline_depth()

extern "C" __declspec(dllexport) int HarnessEntry(CStatusTable *t, int type, int index)
{
    if (!t) {
        g_sink = (int)ClampTop((float)type, (float)index);
        g_saveFlowObj.Init(0, 0, 0);
        return 0;
    }
    g_status.C_vt_003AAE48::V00();
    t->Update();
    t->SetDone(type, index);
    return t->TryLock(type, index) + t->GetValue(type) + g_status.GetOwnerValue(type, index);
}
