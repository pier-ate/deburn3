// The save flow, between the menus and the save device. g_memCardMaster (0x3F9BA0) has one state per task (idle, check
// before a save, save, load, check when the game starts; 0x3F9BB8, 0x3F9BD0, 0x3F9BF0, 0x3F9C08, 0x3F9C28). Each drives g_memCardSlave
// (0x3F9A30, vtable 0x3AAE00), which does the steps, and tells the menu flow how it went.
//
// In every state UPDATE is passed on to the slave, and NOTIFY is a report of the slave: `a` is a SAVEFLOW_ value, `b` is not used.
// Some reports never come on the Xbox: NOT_FORMATTED, NO_ROOM, ROOM, SAVE_NOT_FORMATTED, UNUSABLE_PROFILE, and 9 and 0x11, whose
// meaning is not known, like that of the message 0x39 to the menus (gamemodes/savestate.h). Once the slots are read, the slave is sent
// back to looking for the device, so that the menus hear when it is gone. After a save (done or failed), a device error, and a failed
// check or load before a save it is not: it stays at the end of its work and reports nothing until the next task.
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
#include "game/memoryblock.h"
#include "frontend/menuflow.h"

// class CB3MemCardSlaveFSM: gamemodes/saveflow.h
#include "gamemodes/saveflow.h"
#include "game/savegame.h"

extern CStateMachine g_memCardSlave;  // 0x003F9A30 (a CB3MemCardSlaveFSM; profile/profiles.cpp)

static const CgsID kSlaveIdle   = 0x93D12267889D607Fui64;
static const CgsID kSlaveCheckForCard    = 0x93D12267661960F7ui64;
static const CgsID kSlaveDataSizeCheck     = 0x93D1226773392A6Fui64;
static const CgsID kSlaveSaving   = 0x93D12267C53B0B63ui64;
static const CgsID kSlaveLoading = 0x93D122679C8FCA23ui64;
static const CgsID kMasterIdle  = 0x93CB4D00AA95607Fui64;

// No task. The menus would still hear whether there is a save device or not, but whoever sets this state makes the slave idle too, and
// then it reports nothing.
class CB3MCMasterIdleState : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
};

// Before a save: looks for the save device and reads the three slots, so that the menus can show what is in them.
class CB3MCMasterPreSaveCheckState : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
    int m_checkPending;                 // +0x18 1 from the start until the slots' files were looked for; no reader found
    int m_slotsDone;                        // +0x1C 1 = the slots are done: the device was only looked for again, do not read them anew
};

// Writes the profile: SAVEEVENT_SAVED to the menus when it is done, SAVEEVENT_SAVE_FAILED when it failed. The formatting that the
// menus can ask for (StartFormat, game/savegame.cpp) changes only the slave's state, so its two reports arrive here as well.
class CB3MCMasterSavingState : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
};

// Reads the three slots to load a profile. Unlike the state before a save it reads them even if looking for their files failed.
class CB3MCMasterLoadingState : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
    int m_slotsDone;                        // +0x18 1 = the slots were read, as in the state before a save
};

// When the game starts: is there room for a save, or are there three already? Tells the menus SAVEEVENT_ROOM (yes) or SAVEEVENT_NO_ROOM
// and goes idle. A device with an error counts as yes: the player gets no message about space then.
class CB3MCMasterBootCheckState : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);
    int m_checkPending;                 // +0x18 no reader found, like the next
    int m_slotsDone;                        // +0x1C
};

// The same as NotifyMenuFlow (game/memorymanager.cpp), written into the caller where the game has it so. Both must stay as they are used.
inline void NotifyMenuFlowInline(int a, int b)
{
    if (g_menuFlow.m_current)
        g_menuFlow.m_current->OnMessage(STATEMSG_NOTIFY, g_menuFlow.m_context, a, b);
}

// Passes the update on to the slave, which does the steps.
inline void UpdateSlave()
{
    if (g_memCardSlave.m_current)
        g_memCardSlave.m_current->OnMessage(STATEMSG_UPDATE, g_memCardSlave.m_context, 0, 0);
}
extern const CStateEntry g_memCardMasterStates[6] = {         // 0x003850A8
    { MCSTATE_MASTER_IDLE, 24 }, { MCSTATE_MASTER_PRE_SAVE_CHECK, 48 }, { MCSTATE_MASTER_SAVING, 80 },
    { MCSTATE_MASTER_LOADING, 104 }, { MCSTATE_MASTER_BOOT_CHECK, 136 }, { 0x0000000000000000ui64, 0 },
};


// FUNCTION: 0x00022660
// Caller 0x18679: g_memCardSlave.Init(&g_memCardMaster, table 0x384F68, clock 0x4AE1E0). Enters the
// first state.
void CB3MemCardSlaveFSM::Init(int context, const CStateEntry *table, CStateClock *clock)
{
    CStateMachine::Init(context, table, clock);
    CState *next = FindState(kSlaveIdle);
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
void CB3MCMasterIdleState::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_UPDATE:
        UpdateSlave();
        break;
    case STATEMSG_NOTIFY:
        switch (a) {
        case SAVEFLOW_DEVICE_READY:
            NotifyMenuFlowInline(SAVEEVENT_DEVICE_READY, 0);
            break;
        case SAVEFLOW_NO_DEVICE:
            NotifyMenuFlowInline(SAVEEVENT_NO_DEVICE, 0);
            break;
        }
        break;
    }
}

// FUNCTION: 0x00022790
void CB3MCMasterPreSaveCheckState::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_ENTER:
        g_memCardSlave.SetState(kSlaveCheckForCard, 0);
        m_checkPending = 1;
        m_slotsDone = 0;
        break;
    case STATEMSG_UPDATE:
        UpdateSlave();
        break;
    case STATEMSG_NOTIFY:
        switch (a) {
        case SAVEFLOW_DEVICE_READY:
            NotifyMenuFlow(SAVEEVENT_DEVICE_READY, 0);
            if (!m_slotsDone)
                g_memCardSlave.SetState(kSlaveDataSizeCheck, 0);
            break;
        case SAVEFLOW_NO_DEVICE:
            NotifyMenuFlow(SAVEEVENT_NO_DEVICE, 0);
            m_slotsDone = 0;
            break;
        case SAVEFLOW_NOT_FORMATTED:
            NotifyMenuFlow(SAVEEVENT_NOT_FORMATTED, 0);
            break;
        case SAVEFLOW_DEVICE_ERROR:
            NotifyMenuFlow(SAVEEVENT_DEVICE_ERROR, 0);
            break;
        case SAVEFLOW_SLOTS_CHECKED:
            g_memCardSlave.SetState(kSlaveLoading, 0);
            m_checkPending = 0;
            break;
        case SAVEFLOW_CHECK_FAILED:
            NotifyMenuFlow(SAVEEVENT_ROOM, 0);
            break;
        case SAVEFLOW_NO_ROOM:
            NotifyMenuFlow(SAVEEVENT_NO_ROOM, 0);
            g_memCardSlave.SetState(kSlaveCheckForCard, 0);
            break;
        case SAVEFLOW_ROOM:
            NotifyMenuFlow(SAVEEVENT_ROOM, 0);
            break;
        case 9:
            m_slotsDone = 1;
            m_checkPending = 0;
            NotifyMenuFlow(SAVEEVENT_UNUSABLE_PROFILE, 0);
            g_memCardSlave.SetState(kSlaveCheckForCard, 0);
            break;
        case SAVEFLOW_SLOTS_READ:
            m_slotsDone = 1;
            m_checkPending = 0;
            g_memCardSlave.SetState(kSlaveCheckForCard, 0);
            NotifyMenuFlow(SAVEEVENT_SLOTS_READ, 0);
            break;
        case 0x11:
            m_slotsDone = 1;
            m_checkPending = 0;
            g_memCardSlave.SetState(kSlaveCheckForCard, 0);
            NotifyMenuFlow(0x39, 0);
            break;
        case SAVEFLOW_UNUSABLE_PROFILE:
            m_slotsDone = 1;
            m_checkPending = 0;
            NotifyMenuFlow(SAVEEVENT_UNUSABLE_PROFILE, 0);
            g_memCardSlave.SetState(kSlaveCheckForCard, 0);
            break;
        case SAVEFLOW_LOAD_FAILED:
            NotifyMenuFlow(SAVEEVENT_LOAD_FAILED, 0);
            break;
        }
        break;
    }
}

// FUNCTION: 0x000229e0
void CB3MCMasterSavingState::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_ENTER:
        g_memCardSlave.SetState(kSlaveSaving, b);
        break;
    case STATEMSG_UPDATE:
        UpdateSlave();
        break;
    case STATEMSG_NOTIFY:
        switch (a) {
        case SAVEFLOW_SAVE_NOT_FORMATTED:
            NotifyMenuFlow(SAVEEVENT_NOT_FORMATTED, 0);
            g_memCardSlave.SetState(kSlaveCheckForCard, 0);
            break;
        case SAVEFLOW_SAVE_FAILED:
            NotifyMenuFlow(SAVEEVENT_SAVE_FAILED, 0);
            break;
        case SAVEFLOW_SAVED:
            NotifyMenuFlow(SAVEEVENT_SAVED, 0);
            break;
        case SAVEFLOW_DONE:
            NotifyMenuFlow(SAVEEVENT_FORMATTED, 0);
            break;
        case SAVEFLOW_FAILED:
            NotifyMenuFlow(SAVEEVENT_FORMAT_FAILED, 0);
            g_memCardSlave.SetState(kSlaveCheckForCard, 0);
            break;
        case SAVEFLOW_NO_DEVICE:
            NotifyMenuFlow(SAVEEVENT_NO_DEVICE, 0);
            break;
        case SAVEFLOW_NOT_FORMATTED:
            NotifyMenuFlow(SAVEEVENT_NOT_FORMATTED, 0);
            break;
        }
        break;
    }
}

// FUNCTION: 0x00022b30
void CB3MCMasterLoadingState::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_ENTER:
        g_memCardSlave.SetState(kSlaveCheckForCard, 0);
        m_slotsDone = 0;
        break;
    case STATEMSG_UPDATE:
        UpdateSlave();
        break;
    case STATEMSG_NOTIFY:
        switch (a) {
        case SAVEFLOW_DEVICE_READY:
            NotifyMenuFlow(SAVEEVENT_DEVICE_READY, 0);
            if (!m_slotsDone)
                g_memCardSlave.SetState(kSlaveDataSizeCheck, 0);
            break;
        case SAVEFLOW_NO_DEVICE:
            NotifyMenuFlow(SAVEEVENT_NO_DEVICE, 0);
            m_slotsDone = 0;
            break;
        case SAVEFLOW_NOT_FORMATTED:
            NotifyMenuFlow(SAVEEVENT_NOT_FORMATTED, 0);
            break;
        case SAVEFLOW_DEVICE_ERROR:
            NotifyMenuFlow(SAVEEVENT_DEVICE_ERROR, 0);
            break;
        case SAVEFLOW_SLOTS_CHECKED:
        case SAVEFLOW_CHECK_FAILED:
            g_memCardSlave.SetState(kSlaveLoading, 0);
            break;
        case SAVEFLOW_ROOM:
            NotifyMenuFlow(SAVEEVENT_ROOM, 0);
            g_memCardSlave.SetState(kSlaveCheckForCard, 0);
            break;
        case SAVEFLOW_NO_ROOM:
            NotifyMenuFlow(SAVEEVENT_NO_ROOM, 0);
            g_memCardSlave.SetState(kSlaveCheckForCard, 0);
            break;
        case 9:
            NotifyMenuFlow(SAVEEVENT_UNUSABLE_PROFILE, 0);
            g_memCardSlave.SetState(kSlaveCheckForCard, 0);
            break;
        case SAVEFLOW_SLOTS_READ:
            NotifyMenuFlow(SAVEEVENT_SLOTS_READ, 0);
            m_slotsDone = 1;
            g_memCardSlave.SetState(kSlaveCheckForCard, 0);
            break;
        case 0x11:
            NotifyMenuFlow(0x39, 0);
            m_slotsDone = 1;
            g_memCardSlave.SetState(kSlaveCheckForCard, 0);
            break;
        case SAVEFLOW_UNUSABLE_PROFILE:
            NotifyMenuFlow(SAVEEVENT_UNUSABLE_PROFILE, 0);
            g_memCardSlave.SetState(kSlaveCheckForCard, 0);
            break;
        case SAVEFLOW_LOAD_FAILED:
            NotifyMenuFlow(SAVEEVENT_LOAD_FAILED, 0);
            g_memCardSlave.SetState(kSlaveCheckForCard, 0);
            break;
        }
        break;
    }
}

// FUNCTION: 0x00022d30
void CB3MCMasterBootCheckState::OnMessage(int msg, int context, int a, int b)
{
    switch (msg) {
    case STATEMSG_ENTER:
        g_memCardSlave.SetState(kSlaveCheckForCard, 0);
        m_checkPending = 1;
        m_slotsDone = 0;
        break;
    case STATEMSG_UPDATE:
        UpdateSlave();
        break;
    case STATEMSG_NOTIFY:
        switch (a) {
        case SAVEFLOW_DEVICE_READY:
            if (g_saveDevice.m_freeClusters >= g_saveJob.m_clustersNeeded) {
                    g_memCardSlave.SetState(kSlaveIdle, 0);
                    g_memCardMaster.SetState(kMasterIdle, 0);
                    NotifyMenuFlowInline(SAVEEVENT_ROOM, 0);
            } else {
                    if (g_saveDevice.CountSaves(0) >= 3) {
                        g_memCardSlave.SetState(kSlaveIdle, 0);
                        g_memCardMaster.SetState(kMasterIdle, 0);
                        NotifyMenuFlow(SAVEEVENT_ROOM, 0);
                    } else {
                        g_memCardSlave.SetState(kSlaveIdle, 0);
                        g_memCardMaster.SetState(kMasterIdle, 0);
                        NotifyMenuFlow(SAVEEVENT_NO_ROOM, 0);
                    }
            }
            break;
        case SAVEFLOW_DEVICE_ERROR:
            NotifyMenuFlowInline(SAVEEVENT_ROOM, 0);
            g_memCardSlave.SetState(kSlaveIdle, 0);
            g_memCardMaster.SetState(kMasterIdle, 0);
            break;
        }
        break;
    }
}

// The save flow with its five states (g_memCardMasterStates above holds their offsets).
// The other files declare it with a base class, so the names they use are aliases of this object.
class CSaveFlowObject : public CB3MemCardMasterFSM
{
public:
    CB3MCMasterIdleState m_idle;              // +0x18
    CB3MCMasterPreSaveCheckState m_preSaveCheck;               // +0x30 (+0x48, +0x4C: also set by savegame.cpp)
    CB3MCMasterSavingState m_saving;             // +0x50
    CB3MCMasterLoadingState m_loading;             // +0x68 (+0x80: also set by savegame.cpp)
    CB3MCMasterBootCheckState m_bootCheck;               // +0x88
};
typedef char CheckSize_CSaveFlowObject[sizeof(CSaveFlowObject) == 0xA8 ? 1 : -1];
CSaveFlowObject g_saveFlowObject;                        // 0x003F9BA0
#pragma comment(linker, "/alternatename:?g_memCardMaster@@3VCStateMachine@@A=?g_saveFlowObject@@3VCSaveFlowObject@@A")