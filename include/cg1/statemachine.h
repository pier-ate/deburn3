// State machines: an owner (CStateMachine) with a table of states (CState), one of them current. The menus, the
// cameras of a race, and loading and saving are built from them. Code: src/cg1/fs/statemachine.cpp.
//
// Owners in the game:
//   - g_menuFlow 0x567170, the menus (CB3MenuFlowFSM, vtable 0x3AC188, table 0x38A8F0 with 58 rows for 57 states: one stands
//     there twice);
//   - a camera manager for each of the two players, at g_game+0x28980 (CB3PlayerCameraManager, race/playerflow.h, vtable 0x3AA0E0;
//     Setup 0x1673E0 calls CStateMachine::Init);
//   - g_memCardSlave 0x3F9A30 (vtable 0x3AAE00) and g_memCardMaster 0x3F9BA0 (0x3AAE28), loading and saving (gamemodes/saveflow.h).
// The menus and the memory card pass the clock of the game object to Init, CB3Game::clock (0x4AE1E0); the camera managers pass
// g_raceClock (0x60EA00), which stops with the race and runs slower in slow motion (cg1/raceclock.h).
//
// How a change goes: SetState sends LEAVE to the old state, makes the new one current, and sends it ENTER. An id that the owner's
// table does not have leaves the machine without a state (m_current = 0); the state that is current already gets no message.
#ifndef CG1_STATEMACHINE_H
#define CG1_STATEMACHINE_H

#include "core/defs.h"                // CgsID

// Messages delivered to CState::OnMessage. `context` is always the owner's m_context.
enum EStateMsg
{
    STATEMSG_INIT     = 0,              // Init: sent to every state in table order (a = b = 0)
    STATEMSG_SHUTDOWN = 1,              // Shutdown: sent to every state in table order (a = b = 0)
    STATEMSG_LEAVE    = 2,              // to the outgoing state: a = next CState*, b = SetState's arg
    STATEMSG_ENTER    = 3,              // to the incoming state: a = previous CState*, b = SetState's arg
    STATEMSG_UPDATE   = 4,              // Update: to the current state (a = b = 0)
    STATEMSG_NOTIFY   = 5               // Notify(a, b): to the current state (e.g. a screen result)
};

// The clock handed to Init: a CRaceClock (cg1/raceclock.h), of which only the time is read here.
struct CStateClock
{
    char  m_pad[0x20];
    float m_time;                       // +0x20 seconds (in CB3Game::clock it is 0x4AE200, also the pad activity clock)
};

// A state. One virtual slot (ret 0x10).
class CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b) = 0;

public:
    // The __int64 aligns m_id to 8 (/Zp8), so +0x04 is padding.
    CgsID m_id;                         // +0x08, copied from the owner's table by Init
    float m_enterTime;                  // +0x10, -1 after Init, clock time when entered (SetState)
    int   m_pad14;                         // +0x14 (padding to the 8-byte alignment)
};
typedef char CheckSize_CState[sizeof(CState) == 0x18 ? 1 : -1];

// A state that ignores every message (vtable 0x3AAE18). Instances: the idle
// state of g_memCardSlave at 0x3F9A48 (owner+0x18), and the state at +0x1C8 of each camera manager
// (game/gameobj.cpp).
class CNullState : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x21D50 (ret 0x10, does nothing; profiles.cpp)
};

// One row of an owner's state table: the state's id and its member offset in the owner. The table
// ends with a zero id. 16 bytes per row (the __int64 pads the struct to 8).
struct CStateEntry
{
    CgsID m_id;
    int   m_offset;
};
typedef char CheckSize_CStateEntry[sizeof(CStateEntry) == 0x10 ? 1 : -1];

// The owner: tells the current state everything that happens, and changes it.
class CStateMachine
{
public:
    virtual void Init(int context, const CStateEntry *table, CStateClock *clock);  // 0x1B4170
    virtual void Shutdown();                                                       // 0x1B41F0
    virtual void Update();                                                         // 0x15570
    virtual void Notify(int a, int b);                                             // 0x1B4230
    virtual void OnLeave(CState *next, int arg);                                   // 0x1B42B0
    virtual void OnEnter(CState *prev, int arg);                                   // 0x1B42E0

    CState *FindState(CgsID id);        // 0x1B4260 (this in EBX, ret 8)
    void    SetState(CgsID id, int arg); // 0x146E0 (this on the stack, arg in EDI, ret 0xC)

public:
    CState            *m_current;       // +0x04
    int                m_context;       // +0x08, passed to every OnMessage
    const CStateEntry *m_table;         // +0x0C
    CStateClock       *m_clock;         // +0x10
    float              m_enterTime;     // +0x14, -1 after Init, clock time of the last SetState
};
typedef char CheckSize_CStateMachine[sizeof(CStateMachine) == 0x18 ? 1 : -1];

// The id that stands for "no state": FSM_NOSTATE_ in base 40.
#define STATEID_NONE 0x6D6123044330FCCFui64

// Inline functions used by the game modules.

// The id of a flow's current state (STATEID_NONE when there is none). Must stay inline: StartPreSaveCheck and
// StartLoad expand it, others call its copy at 0x182E0 (savegame.cpp).
inline CgsID CurrentStateId(const CStateMachine *sm)
{
    if (sm->m_current == 0)
        return STATEID_NONE;
    return sm->m_current->m_id;
}

// CStateMachine::SetState (0x146E0) as an inline function, for the places where the game has it expanded; the others call SetState.
// The two do the same but give other code, so do not change one for the other. Must stay __forceinline.
__forceinline void ChangeState(CStateMachine *sm, CgsID id, int arg)
{
    CState *next = sm->FindState(id);
    if (sm->m_current != next) {
        sm->OnLeave(next, arg);
        CState *prev = sm->m_current;
        sm->m_current = next;
        if (sm->m_clock) {
            sm->m_enterTime = sm->m_clock->m_time;
            if (next)
                next->m_enterTime = sm->m_clock->m_time;
        }
        sm->OnEnter(prev, arg);
    }
}

#endif
