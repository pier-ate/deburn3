// State-machine owner (vtable family F03, interface I07) and its states (I01), as far as the
// game-mode code uses them. See docs/research/classes.md sections 3 and 4.
// TODO(merge): shared with the frontend flow (g_obj_567170) and app tasks; move to a core header.
#ifndef GAMEMODES_STATEMACHINE_H
#define GAMEMODES_STATEMACHINE_H

typedef unsigned __int64 CgsID;         // 64-bit hashed identifier (subsystems.md section 5.7)

// I01: one-slot message handler.
class CState
{
public:
    virtual void OnMessage(int msg, int a, int b, int c) = 0;

    char m_pad[0x10 - 4];
    int  m_context;                     // +0x10
};

// One row of the owner's child table: { key != 0, offset of the child state in the owner }.
struct CStateEntry
{
    CgsID m_id;
    int   m_offset;
    int   m_pad;
};

struct CStateContext
{
    char m_pad[0x20];
    int  m_value;                       // +0x20
};

// F03 owner. Slot 0 is the base Init 0x1B4170; slots 1-5 are 0x1B41F0/0x15570/0x1B4230/
// 0x1B42B0/0x1B42E0.
class CStateMachine
{
public:
    virtual void Init(int a, int b, int c);
    virtual void Slot1();
    virtual void Slot2();
    virtual void Slot3(int a, int b);
    virtual void OnLeave(CState *next, int arg);
    virtual void OnEnter(CState *prev, int arg);

    CState *FindState(CgsID id);        // 0x1B4260 (this in EBX, callee-pop)
    void    SetState(CgsID id, int arg); // 0x146E0 (this on the stack, arg in EDI, ret 0xC)

    CState        *m_current;           // +0x04
    int            m_08;
    CStateEntry   *m_table;             // +0x0C
    CStateContext *m_context;           // +0x10
    int            m_contextValue;      // +0x14
};

#endif
