// The save-flow owner's Init and the game's status table (config/tu_split.csv tu 33,
// 0x22EF0-0x23BD0). 0x22EF0 is slot 0 of g_saveFlow's class (vtable 0x3AAE28); the rest are
// slots of the derived status table at 0x3F9CC0 (vtable 0x3AAE48), which adds six locks
// (types 4 and 0x1D-0x20) and three physical buffers to CStatusTable (game/statustable.h).
// Placeholder names.
#include "cg1/statemachine.h"
#include "gamemodes/savestate.h"
#include "game/statustable.h"
#include "game/locks.h"
#include "core/defs.h"
#include "core/maths.h"

// XAPI (not LTCG).
extern "C" void __stdcall XPhysicalFree(void *address);

class C_vt_003AAE28 : public CStateMachine
{
public:
    virtual void Init(int context, const CStateEntry *table, CStateClock *clock);
};

static const CgsID kSaveFlowIdle = 0x93CB4D00AA95607Fui64;

// The derived status table (0x3F9CC0).
struct C_vt_003AAE48 : CStatusTable
{
    virtual void V01();                         // slot 1, 0x237D0: frees the buffers
    virtual void Update();                      // slot 2, 0x23800
    virtual int  TryLock(int type, int index);  // slot 3, 0x23870
    virtual void SetDone(int type, int index);  // slot 4, 0x239E0
    virtual int  GetValue(int type);            // slot 6, 0x23B00
    // slot 5, 0x23AB0 (the base declares `void V05()`; the real signature is (type, index)).
    // Kept non-virtual here: a differing override would add a slot.
    int GetOwnerValue(int type, int index);

    CLock m_lock1D;                             // +0x98C type 0x1D
    CLock m_lock4[2];                           // +0x99C type 4, modes 1 and 2 (mode 0: r920)
    CLock m_lock1E;                             // +0x9BC
    CLock m_lock1F;                             // +0x9CC
    CLock m_lock20;                             // +0x9DC
    void *m_buffers[3];                         // +0x9EC XPhysicalAlloc'd by slot 0 (0x22F60)
};

static inline CLock &RecLock(CStatusRec &r)
{
    return *reinterpret_cast<CLock *>(&r.state);
}

// CLock::TryAcquire (0x18BB0) written out: the game inlines it here for the types this class adds.
// TODO(merge): game/locks.h could make TryAcquire an inline.
static inline int TryAcquireInline(CLock &lock, int id)
{
    if (lock.owner >= 0 && lock.owner != id)
        return 0;
    if (lock.busy != 0)
        return 0;
    lock.busy = -1;
    return lock.value;
}

// FUNCTION: 0x00022ef0
// Caller 0x18660: g_saveFlow.Init(...). Enters the idle state (SetState written out).
void C_vt_003AAE28::Init(int context, const CStateEntry *table, CStateClock *clock)
{
    CStateMachine::Init(context, table, clock);
    CState *next = FindState(kSaveFlowIdle);
    if (m_current != next) {
        OnLeave(next, 0);
        CState *prev = m_current;
        m_current = next;
        if (m_clock) {
            m_enterTime = m_clock->m_time;
            if (next)
                next->m_enterTime = m_clock->m_time;
        }
        OnEnter(prev, 0);
    }
}

// FUNCTION: 0x000237d0
void C_vt_003AAE48::V01()
{
    XPhysicalFree(m_buffers[0]);
    XPhysicalFree(m_buffers[1]);
    XPhysicalFree(m_buffers[2]);
}

// FUNCTION: 0x00023800
void C_vt_003AAE48::Update()
{
    CStatusTable::Update();
    if (m_lock1D.busy > 0)
        m_lock1D.busy--;
    if (m_lock1E.busy > 0)
        m_lock1E.busy--;
    if (m_lock1F.busy > 0)
        m_lock1F.busy--;
    if (m_lock20.busy > 0)
        m_lock20.busy--;
    if (m_lock4[0].busy > 0)
        m_lock4[0].busy--;
    if (m_lock4[1].busy > 0)
        m_lock4[1].busy--;
}

// FUNCTION: 0x00023870
int C_vt_003AAE48::TryLock(int type, int index)
{
    switch (type) {
    case 0x1D:
        return TryAcquireInline(m_lock1D, mode);
    case 0x1E:
        return TryAcquireInline(m_lock1E, mode);
    case 0x1F:
        return TryAcquireInline(m_lock1F, mode);
    case 0x20:
        return TryAcquireInline(m_lock20, mode);
    case 4:
        if (mode == 0)
            return RecLock(r920).TryAcquire(mode);
        else if (mode == 2)
            return m_lock4[1].TryAcquire(mode);
        else
            return m_lock4[0].TryAcquire(mode);
    default:
        return CStatusTable::TryLock(type, index);
    }
}

// FUNCTION: 0x000239e0
void C_vt_003AAE48::SetDone(int type, int index)
{
    switch (type) {
    case 0x1D:
        m_lock1D.busy = kStatusDone;
        break;
    case 0x1E:
        m_lock1E.busy = kStatusDone;
        break;
    case 0x20:
        m_lock20.busy = kStatusDone;
        break;
    case 0x1F:
        m_lock1F.busy = kStatusDone;
        break;
    case 4:
        if (mode == 0)
            r920.state = kStatusDone;
        else if (mode == 2)
            m_lock4[1].busy = kStatusDone;
        else
            m_lock4[0].busy = kStatusDone;
        break;
    default:
        CStatusTable::SetDone(type, index);
        break;
    }
}

// FUNCTION: 0x00023b00
int C_vt_003AAE48::GetValue(int type)
{
    switch (type) {
    case 0x1D:
        return m_lock1D.pad;
    case 0x1E:
        return m_lock1E.pad;
    case 0x1F:
        return m_lock1F.pad;
    case 0x20:
        return m_lock20.pad;
    case 4:
        if (mode == 0)
            return r920.value;
        else if (mode == 2)
            return m_lock4[1].pad;
        else
            return m_lock4[0].pad;
    default:
        return CStatusTable::GetValue(type);
    }
}

// FUNCTION: 0x00023ab0  (NONMATCHING: logic and layout match; the game keeps mode in EDX and the owner in EAX in the mode==2 arm, and the same in the other arm, this build swaps the two registers. Non-virtual here: the base declares slot 5 as void V05())
// Slot 5: for type 0xD, the id of the first record of the current mode's group when that group
// is unowned or owned by the current mode; 0 otherwise.
int C_vt_003AAE48::GetOwnerValue(int type, int index)
{
    if (type == 0xD) {
        if (mode == 2) {
            if (r810.f8 < 0 || r810.f8 == mode)
                return r820[0].id;
        } else {
            if (r350.f8 >= 0 && r350.f8 != mode)
                return 0;
            return r360[0].id;
        }
    }
    return 0;
}

// FUNCTION: 0x00023bb0 ?MinF@@
// Out-of-line copy of the core/maths.h inline, called (cdecl) from the AI at 0x16CCDC/0x16D07C.
HEADER_INLINE(float MinF(float a, float b))
