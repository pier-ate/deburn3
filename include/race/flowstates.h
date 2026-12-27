// The camera states of a player's flow (race/playerflow.h) that keep little or nothing of their own. They are constructed in
// game/gameobj.cpp (0x15900), which therefore holds their tables 0x3A9044 .. 0x3AA0DC.
// Each state's messages are handled in the file named after its table.
#ifndef RACE_FLOWSTATES_H
#define RACE_FLOWSTATES_H

#include "cg1/statemachine.h"

struct CPlayerFlow;

// Plays the camera request it is entered with (src/race/requestcamerastate.cpp).
class C_vt_003A9044 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x168CF0
};

// src/race/keytrackstate.cpp
class C_vt_003A94F8 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x168260

    CgsID m_prevId;                     // +0x18
};

// The racing state. Its notifications move the flow into the crash / takedown / finish presentation states (CStateMachine::SetState;
// src/race/racingstate.cpp).
class C_vt_003A9510 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x167F50
};

// Picks another racer to watch every few seconds (src/race/watchotherstate.cpp).
class C_vt_003A964C : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x168E50

    void PickNext(CPlayerFlow *flow);   // 0x168D60 (this=ECX, flow=EAX)

    float m_time;                       // +0x18 time since the last pick
    float m_wait;                       // +0x1C time until the next pick
};

// Keeps the replay camera moving (src/race/replaycamerastate.cpp).
class C_vt_003A9C3C : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x168A40

    static void Begin(CPlayerFlow *flow);   // 0x168B80 (flow=EAX)
};

// Remembers which state comes next and goes there when notified with 0x17 (src/race/waitcamerastate.cpp).
class C_vt_003A9D4C : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x1682A0

    CgsID m_next;                       // +0x18
};

// Remembers the state to return to and answers a few notifications (src/race/returnstate.cpp).
class C_vt_003AA0D8 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x168170

    CgsID m_prevId;                     // +0x18
};

// Watches the player's own racer (src/race/watchownstate.cpp).
class C_vt_003AA0DC : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);     // 0x168BF0
};

#endif
