// State machines: the F03 owner (interface I07, six virtual slots) and its I01 states.
//
// Authoritative shared header (it replaced the deleted include/frontend/statemachine.h and
// include/gamemodes/statemachine.h). The base methods are matched in src/cg1/fs/statemachine.cpp
// (0x1B4170-0x1B42E0); see docs/research/wave1-cg1.md for the evidence behind every name below.
//
// Owners in the game:
//   - g_menuFlow 0x567170 (vtable 0x3AC188, 57 states, table 0x38A8F0);
//   - two per-player objects at g_game+0x28980 (vtable 0x3AA0E0);
//   - static .data owners 0x3F9A30 (0x3AAE00) and 0x3F9BA0 (0x3AAE28);
//   - the app owner around 0x167400 (CStateMachine::Init called directly).
// Every owner seen passes the global clock 0x4AE1E0 to Init.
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

// The clock handed to Init (in practice the global timer 0x4AE1E0); only its time is read.
struct CStateClock
{
    char  m_pad[0x20];
    float m_time;                       // +0x20 (0x4AE200, also the pad activity clock)
};

// I01: a state. One virtual slot (16 bytes of arguments, ret 0x10).
class CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b) = 0;

public:
    // The __int64 aligns m_id to 8 (/Zp8), so +0x04 is padding.
    CgsID m_id;                         // +0x08, copied from the owner's table by Init
    float m_enterTime;                  // +0x10, -1 after Init, clock time when entered (SetState)
    int   m_14;                         // +0x14 (padding to the 8-byte alignment)
};
typedef char CheckSize_CState[sizeof(CState) == 0x18 ? 1 : -1];

// A state that ignores every message (vtable 0x3AAE18; placeholder name). Instances: the static
// owner 0x3F9A30's state at 0x3F9A48 (owner+0x18) and the per-player flows' member at +0x1C8
// (game/gameobj.cpp). Formerly include/game/c_vt_003aae18.h (p139_tiny).
class C_vt_003AAE18 : public CState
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

// F03 owner (I07: argument bytes 12/0/0/8/8/8).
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

// Header inlines used by the game modules (were include/game/flowstate.h and track/series.h's
// FlowSetState).

// The id of a flow's current state (0x6D6123044330FCCF when there is none). StartLoad and
// StartDelete inline it; its out-of-line copy (0x182E0) heads savegame.cpp.
inline CgsID CurrentStateId(const CStateMachine *sm)
{
    if (sm->m_current == 0)
        return 0x6D6123044330FCCFui64;
    return sm->m_current->m_id;
}

// CStateMachine::SetState (0x146E0) as an inline: savegame, eventrecords and the two task modules
// (track/gamedata.cpp, track/C_vt_003AA0F8.cpp) have it inlined; the owner's virtuals are still
// called through its vtable. Everything else calls the out-of-line SetState.
// esc679: __forceinline (the whole-program link called an out-of-line copy from 0x25050 / 0x26D30;
// the game's only out-of-line form is SetState itself).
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
