// Tiny vtable stubs (< 0x18 bytes) shared by several game-mode / state-machine vtables.
// Each is a non-virtual member here (the vtable slots that point at them live in other classes);
// the harness pins them to keep the declared thiscall. Only ADDS declarations.
#ifndef GAME_VTSTUBS_P138_H
#define GAME_VTSTUBS_P138_H

#include "cg1/statemachine.h"

// src/game/gameobj.cpp (0x15510-0x17750)
struct CModeStubsA
{
    char m_pad00[0x49];
    bool m_49;                              // +0x49
    bool m_4a;                              // +0x4A
    char m_pad4b[0x64 - 0x4B];
    int  m_64;                              // +0x64
    int  m_68;                              // +0x68
    int  m_6c;                              // +0x6C
    int  m_70;                              // +0x70

    int  RetMinus1();                       // 0x15590 (or eax,-1)
    int  Get68();                           // 0x156C0
    int  Get64();                           // 0x156E0
    int  Get6C();                           // 0x15710
    int  Get70();                           // 0x15720
    bool False4(int a);                     // 0x155B0 (ret 4)
    bool True8(int a, int b);               // 0x155C0 (ret 8)
    void Set49();                           // 0x15670
    void Set4A();                           // 0x15680
};

struct CStateMachineThunk : public CStateMachine
{
    void InitThunk(int context, const CStateEntry *table, CStateClock *clock);  // 0x15560 (jmp 0x1B4170)
};

// src/gamemodes/gamemodes_007.cpp (0x243d0-0x27cc0)
struct CModeStubsB
{
    char m_pad00[0x51];
    bool m_51;                              // +0x51

    void Nop4(int a);                       // 0x249B0 (ret 4)
    int  RetZero();                         // 0x24B90
    void Nop8(int a, int b);                // 0x24BA0 (ret 8)
    bool False16(int a, int b, int c, int d);   // 0x249C0 (ret 0x10)
    bool Get51();                           // 0x26B40
};

#endif
