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
    int  Ret7();                            // 0x155E0 (mov eax,7)
    int  Ret6();                            // 0x15600 (mov eax,6)
    int  Ret13();                            // 0x15630 (mov eax,13)
    int  Ret15();                            // 0x15640 (mov eax,15)
    int  Ret8();                            // 0x15660 (mov eax,8)
    int  Ret16();                            // 0x15690 (mov eax,16)
    int  Ret17();                            // 0x156A0 (mov eax,17)
    int  Ret18();                            // 0x156B0 (mov eax,18)
    int  Ret19();                            // 0x156D0 (mov eax,19)
    int  Ret20();                            // 0x15700 (mov eax,20)
    int  Ret3();                            // 0x17740 (mov eax,3)
    float Ret1f();                          // 0x155A0 (fld 1.0)
};

// p142_tiny: stubs on game-mode objects (gameobj.cpp)
struct CModeStubsC
{
    char m_pad00[0x40];
    int  m_40;                              // +0x40
    char m_pad44[0x11E - 0x44];
    unsigned char m_11e;                    // +0x11E

    bool Is40Eq2();                         // 0x155D0
    bool Is40Eq3();                         // 0x155F0
    unsigned char Get11e();                 // 0x15740
};

struct CStateMachineThunk : public CStateMachine
{
    void InitThunk(int context, const CStateEntry *table, CStateClock *clock);  // 0x15560 (jmp 0x1B4170)
};

// src/gamemodes/gamemodes_007.cpp (0x243d0-0x27cc0)
struct CModeStubsB
{
    char m_pad00[4];
    bool m_04;                              // +0x04
    bool m_05;                              // +0x05
    char m_pad06[0x40 - 6];
    int  m_40;                              // +0x40
    char m_pad44[0x4C - 0x44];
    bool m_4c;                              // +0x4C
    bool m_4d;                              // +0x4D
    char m_pad4e[0x51 - 0x4E];
    bool m_51;                              // +0x51

    void Nop4(int a);                       // 0x249B0 (ret 4)
    int  RetZero();                         // 0x24B90
    void Nop8(int a, int b);                // 0x24BA0 (ret 8)
    bool False16(int a, int b, int c, int d);   // 0x249C0 (ret 0x10)
    bool Get51();                           // 0x26B40
    bool True16(int a, int b, int c, int d);    // 0x26BA0 (ret 0x10)
    // p142_tiny
    int  Ret14();                           // 0x24B80
    int  Ret10();                           // 0x269C0
    int  Ret2();                            // 0x271E0
    float Ret3f();                          // 0x24B50 (fld 3.0)
    bool Is40Eq4();                         // 0x26C10
    void Clear51_40();                      // 0x25FC0
    void Clear04_40_05();                   // 0x247C0
    void Clear51_40_05();                   // 0x26890
    bool Set4c4dThen26CC0();                // 0x25040 (tail jmp 0x26CC0)
    unsigned char Get2E(int i);             // 0x278A0 (ret 4)
};

// src/profile/profile_001.cpp: CNetRaceTask::GetLapCount view (real class has pad1c4[] across +0x1CC)
struct CNetRaceLapView
{
    char m_pad00[0x1CC];
    int  m_1cc;                             // +0x1CC
    int  GetLapCount();                     // 0x1AF30
};

#endif
