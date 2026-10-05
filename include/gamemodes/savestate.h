// The save-flow state 0x3F9AE0 (vtable 0x3AADEC, I01) and the objects it drives. Placeholder names.
#ifndef GAMEMODES_SAVESTATE_H
#define GAMEMODES_SAVESTATE_H

#include "cg1/statemachine.h"
#include "cg1/savedevice.h"

// The static save-flow owner (0x3F9BA0, vtable 0x3AAE28).
extern CStateMachine g_saveFlow;        // 0x003F9BA0
// The save device lives in the game object g_race (+0x2A220). The former g_saveMode (0x4D1FC0,
// g_race+0x2AE20) is its m_error (+0xC00).
extern CSaveDevice   g_saveDevice;      // 0x004D13C0 (g_race+0x2A220)

// Results the state reports to the owner (Notify's first argument).
enum
{
    SAVEFLOW_FAILED = 0xD,
    SAVEFLOW_DONE   = 0xE,
};
enum { SAVESTATE_NOT_FOUND = 9 };    // Poll() result while nothing is found yet

class C_vt_003AADEC : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);   // 0x22520

    int m_step;                         // +0x18 0 = waiting for the device, 1 = working, 2 = failed, 3 = done
};

// Save-flow state that polls the device once per update (vtable 0x3AADFC; 0x21D60; profiles.cpp).
class C_vt_003AADFC : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);   // 0x21D60
};

// Save-flow state that looks for the profile files one slot at a time (vtable 0x3AADF8; 0x21EB0; profiles.cpp).
class C_vt_003AADF8 : public CState
{
public:
    virtual void OnMessage(int msg, int context, int a, int b);   // 0x21EB0

    int m_step;                         // +0x18 0 = failed, 1 = look for the slot's file, 2 = wait for the answer, 3 = next slot, 4 = done
};

#endif
