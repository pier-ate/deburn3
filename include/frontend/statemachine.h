// F03 state-machine owner and I01 states (docs/research/classes.md). The owner's base methods
// live at 0x1B4170-0x1B42E0 (engine services, end of game code). Names are descriptive
// placeholders.
// MERGE ITEM: used by the game object too (per-player sub-objects, vtable 0x3AA0E0);
// belongs in a shared header once the engine-services TU is decompiled.
#ifndef FRONTEND_STATEMACHINE_H
#define FRONTEND_STATEMACHINE_H

#include <stddef.h>

// One row of an owner's state table: a 64-bit state id and the state member's offset in the
// owner. 16 bytes per row in the binary (0x38A8F0), so the __int64 forces 8-byte packing (/Zp8).
struct CStateClock
{
    char  pad[0x20];
    float time;                         // +0x20
};

struct CStateEntry
{
    unsigned __int64 id;
    int              offset;
};

// I01: one slot, 16 bytes of arguments (ret 0x10).
class CState
{
public:
    virtual void OnMessage(int msg, int a, int b, int c) = 0;

public:
    // MSVC pads the vptr to 8 bytes here because of the __int64 (nothing lives at +0x04).
    unsigned __int64 m_id;              // +0x08, written by CStateMachine::Init
    float            m_10;              // +0x10
    int              m_14;
};
typedef char CheckSize_CState[sizeof(CState) == 0x18 ? 1 : -1];

// I07: six slots, 12/0/0/8/8/8 argument bytes.
class CStateMachine
{
public:
    virtual void Init(int arg0, const CStateEntry *states, CStateClock *clock);    // 0x1B4170
    virtual void Slot1();                                               // 0x1B41F0
    virtual void Slot2();                                               // 0x15570
    virtual void Slot3(int a, int b);                                   // 0x1B4230
    virtual void Enter(CState *s, int arg);                                // 0x1B42B0
    virtual void Leave(CState *s, int arg);                                // 0x1B42E0

    CState *FindState(unsigned __int64 id);                             // 0x1B4260 (this in EBX)
    void    ChangeState(unsigned __int64 id, int arg);                  // 0x146E0

public:
    CState             *m_current;      // +0x04
    int                 m_arg0;         // +0x08
    const CStateEntry  *m_states;       // +0x0C
    struct CStateClock *m_clock;        // +0x10 (Init's third argument)
    float               m_14;           // +0x14
};

#endif
