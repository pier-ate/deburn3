// The save-flow owners' states (config/tu_split.csv tu 32, 0x22660-0x22EF0). The static owner
// 0x3F9A30 (g_saveFlowMaster, vtable 0x3AAE00) enters its first state from Init; the I01 states
// of g_saveFlow (0x3F9BA0: 0x3F9BB8, 0x3F9BD0, 0x3F9BF0, 0x3F9C08, 0x3F9C28) drive it, pass the
// update on to its current state and report results to the front-end flow. Placeholder names.
#include "core/consts/barrier.h"
#include "core/consts/frametime.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "cg1/statemachine.h"
#include "gamemodes/savestate.h"
#include "game/locks.h"
#include "frontend/menuflow.h"

// class C_vt_003AAE00: gamemodes/saveflow.h
#include "gamemodes/saveflow.h"
#include "game/savegame.h"

extern CStateMachine g_saveFlowMaster;  // 0x003F9A30 (a C_vt_003AAE00; game/locks.cpp)

static const CgsID kScreenStart   = 0x93D12267889D607Fui64;
static const CgsID kScreenIdle    = 0x93D12267661960F7ui64;
static const CgsID kScreenAsk     = 0x93D1226773392A6Fui64;
static const CgsID kScreenCheck   = 0x93D12267C53B0B63ui64;
static const CgsID kScreenWorking = 0x93D122679C8FCA23ui64;
static const CgsID kSaveFlowIdle  = 0x93CB4D00AA95607Fui64;

class C_vt_003AAE44 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
};

class C_vt_003AAE40 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
    int m_18;                           // +0x18
    int m_retry;                        // +0x1C
};

class C_vt_003AAE24 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
};

class C_vt_003AAE20 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
    int m_retry;                        // +0x18
};

class C_vt_003AAE1C : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
    int m_18;                           // +0x18
    int m_1c;                           // +0x1C
};

// CStateMachine::Notify, inlined (the game's copy is the header inline behind vtable slot 3).
// TODO(merge): cg1/statemachine.h could define Notify/Update inline in the class.
inline void NotifyMenuFlowInline(int a, int b)
{
    if (g_menuFlow.m_current)
        g_menuFlow.m_current->OnMessage(STATEMSG_NOTIFY, g_menuFlow.m_context, a, b);
}

// Passes the update on to the save screens' current state.
inline void UpdateSaveScreens()
{
    if (g_saveFlowMaster.m_current)
        g_saveFlowMaster.m_current->OnMessage(STATEMSG_UPDATE, g_saveFlowMaster.m_context, 0, 0);
}
extern const CStateEntry g_saveFlowStates[6] = {         // 0x003850A8
    { 0x93CB4D00AA95607Fui64, 24 }, { 0x93CB4D00D778FCEFui64, 48 }, { 0x93CB4D00E7330B63ui64, 80 },
    { 0x93CB4D00BE87CA23ui64, 104 }, { 0x93CB4D008244256Fui64, 136 }, { 0x0000000000000000ui64, 0 },
};


// FUNCTION: 0x00022660
// Caller 0x18679: g_saveFlowMaster.Init(&g_saveFlow, table 0x384F68, clock 0x4AE1E0). Enters the
// first screen (SetState written out: its body is inlined here).
void C_vt_003AAE00::Init(int context, const CStateEntry *table, CStateClock *clock)
{
    CStateMachine::Init(context, table, clock);
    CState *next = FindState(kScreenStart);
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

// FUNCTION: 0x000226d0
void C_vt_003AAE44::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_UPDATE:
        UpdateSaveScreens();
        break;
    case STATEMSG_NOTIFY:
        switch (a) {
        case 0:
            NotifyMenuFlowInline(0x30, 0);
            break;
        case 1:
            NotifyMenuFlowInline(0x31, 0);
            break;
        }
        break;
    }
}

// FUNCTION: 0x00022790
void C_vt_003AAE40::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_ENTER:
        g_saveFlowMaster.SetState(kScreenIdle, 0);
        m_18 = 1;
        m_retry = 0;
        break;
    case STATEMSG_UPDATE:
        UpdateSaveScreens();
        break;
    case STATEMSG_NOTIFY:
        switch (a) {
        case 0:
            NotifyMenuFlow(0x30, 0);
            if (!m_retry)
                g_saveFlowMaster.SetState(kScreenAsk, 0);
            break;
        case 1:
            NotifyMenuFlow(0x31, 0);
            m_retry = 0;
            break;
        case 2:
            NotifyMenuFlow(0x32, 0);
            break;
        case 4:
            NotifyMenuFlow(0x33, 0);
            break;
        case 5:
            g_saveFlowMaster.SetState(kScreenWorking, 0);
            m_18 = 0;
            break;
        case 6:
            NotifyMenuFlow(0x2E, 0);
            break;
        case 7:
            NotifyMenuFlow(0x2F, 0);
            g_saveFlowMaster.SetState(kScreenIdle, 0);
            break;
        case 8:
            NotifyMenuFlow(0x2E, 0);
            break;
        case 9:
            m_retry = 1;
            m_18 = 0;
            NotifyMenuFlow(0x3A, 0);
            g_saveFlowMaster.SetState(kScreenIdle, 0);
            break;
        case 0x10:
            m_retry = 1;
            m_18 = 0;
            g_saveFlowMaster.SetState(kScreenIdle, 0);
            NotifyMenuFlow(0x38, 0);
            break;
        case 0x11:
            m_retry = 1;
            m_18 = 0;
            g_saveFlowMaster.SetState(kScreenIdle, 0);
            NotifyMenuFlow(0x39, 0);
            break;
        case 0x12:
            m_retry = 1;
            m_18 = 0;
            NotifyMenuFlow(0x3A, 0);
            g_saveFlowMaster.SetState(kScreenIdle, 0);
            break;
        case 0x0F:
            NotifyMenuFlow(0x36, 0);
            break;
        }
        break;
    }
}

// FUNCTION: 0x000229e0
void C_vt_003AAE24::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_ENTER:
        g_saveFlowMaster.SetState(kScreenCheck, b);
        break;
    case STATEMSG_UPDATE:
        UpdateSaveScreens();
        break;
    case STATEMSG_NOTIFY:
        switch (a) {
        case 0x0B:
            NotifyMenuFlow(0x32, 0);
            g_saveFlowMaster.SetState(kScreenIdle, 0);
            break;
        case 0x0A:
            NotifyMenuFlow(0x34, 0);
            break;
        case 0x0C:
            NotifyMenuFlow(0x35, 0);
            break;
        case 0x0E:
            NotifyMenuFlow(0x3C, 0);
            break;
        case 0x0D:
            NotifyMenuFlow(0x3B, 0);
            g_saveFlowMaster.SetState(kScreenIdle, 0);
            break;
        case 1:
            NotifyMenuFlow(0x31, 0);
            break;
        case 2:
            NotifyMenuFlow(0x32, 0);
            break;
        }
        break;
    }
}

// FUNCTION: 0x00022b30
void C_vt_003AAE20::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_ENTER:
        g_saveFlowMaster.SetState(kScreenIdle, 0);
        m_retry = 0;
        break;
    case STATEMSG_UPDATE:
        UpdateSaveScreens();
        break;
    case STATEMSG_NOTIFY:
        switch (a) {
        case 0:
            NotifyMenuFlow(0x30, 0);
            if (!m_retry)
                g_saveFlowMaster.SetState(kScreenAsk, 0);
            break;
        case 1:
            NotifyMenuFlow(0x31, 0);
            m_retry = 0;
            break;
        case 2:
            NotifyMenuFlow(0x32, 0);
            break;
        case 4:
            NotifyMenuFlow(0x33, 0);
            break;
        case 5:
        case 6:
            g_saveFlowMaster.SetState(kScreenWorking, 0);
            break;
        case 8:
            NotifyMenuFlow(0x2E, 0);
            g_saveFlowMaster.SetState(kScreenIdle, 0);
            break;
        case 7:
            NotifyMenuFlow(0x2F, 0);
            g_saveFlowMaster.SetState(kScreenIdle, 0);
            break;
        case 9:
            NotifyMenuFlow(0x3A, 0);
            g_saveFlowMaster.SetState(kScreenIdle, 0);
            break;
        case 0x10:
            NotifyMenuFlow(0x38, 0);
            m_retry = 1;
            g_saveFlowMaster.SetState(kScreenIdle, 0);
            break;
        case 0x11:
            NotifyMenuFlow(0x39, 0);
            m_retry = 1;
            g_saveFlowMaster.SetState(kScreenIdle, 0);
            break;
        case 0x12:
            NotifyMenuFlow(0x3A, 0);
            g_saveFlowMaster.SetState(kScreenIdle, 0);
            break;
        case 0x0F:
            NotifyMenuFlow(0x36, 0);
            g_saveFlowMaster.SetState(kScreenIdle, 0);
            break;
        }
        break;
    }
}

// FUNCTION: 0x00022d30
// Checks there is room for a save (or that fewer than three saves exist).
void C_vt_003AAE1C::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_ENTER:
        g_saveFlowMaster.SetState(kScreenIdle, 0);
        m_18 = 1;
        m_1c = 0;
        break;
    case STATEMSG_UPDATE:
        UpdateSaveScreens();
        break;
    case STATEMSG_NOTIFY:
        switch (a) {
        case 0:
            if (g_saveDevice.m_freeClusters >= g_saveJob.m_clustersNeeded) {
                    g_saveFlowMaster.SetState(kScreenStart, 0);
                    g_saveFlow.SetState(kSaveFlowIdle, 0);
                    NotifyMenuFlowInline(0x2E, 0);
            } else {
                    if (g_saveDevice.CountSaves(0) >= 3) {
                        g_saveFlowMaster.SetState(kScreenStart, 0);
                        g_saveFlow.SetState(kSaveFlowIdle, 0);
                        NotifyMenuFlow(0x2E, 0);
                    } else {
                        g_saveFlowMaster.SetState(kScreenStart, 0);
                        g_saveFlow.SetState(kSaveFlowIdle, 0);
                        NotifyMenuFlow(0x2F, 0);
                    }
            }
            break;
        case 4:
            NotifyMenuFlowInline(0x2E, 0);
            g_saveFlowMaster.SetState(kScreenStart, 0);
            g_saveFlow.SetState(kSaveFlowIdle, 0);
            break;
        }
        break;
    }
}

// The save flow with its five states (q33x: from core/objdata.cpp, where it had none of them; g_saveFlowStates above holds their offsets).
// The other files declare it with a base class, so the names they use are aliases of this object.
class CSaveFlowObject : public CSaveFlow
{
public:
    C_vt_003AAE44 m_reset;              // +0x18
    C_vt_003AAE40 m_load;               // +0x30 (+0x48, +0x4C: read by savegame.cpp)
    C_vt_003AAE24 m_saving;             // +0x50
    C_vt_003AAE20 m_delete;             // +0x68 (+0x80: read by savegame.cpp)
    C_vt_003AAE1C m_idle;               // +0x88
};
typedef char CheckSize_CSaveFlowObject[sizeof(CSaveFlowObject) == 0xA8 ? 1 : -1];
CSaveFlowObject g_saveFlowObject;                        // 0x003F9BA0
#pragma comment(linker, "/alternatename:?g_saveFlow@@3VCStateMachine@@A=?g_saveFlowObject@@3VCSaveFlowObject@@A")
#pragma comment(linker, "/alternatename:?g_saveFlow@@3VCSaveFlow@@A=?g_saveFlowObject@@3VCSaveFlowObject@@A")
