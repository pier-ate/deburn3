// The save-flow state 0x3F9AE0 (vtable 0x3AADEC, I01) and the objects it drives. Placeholder names.
#ifndef GAMEMODES_SAVESTATE_H
#define GAMEMODES_SAVESTATE_H

#include "cg1/statemachine.h"
#include "cg1/savedevice.h"

// The static save-flow owner (0x3F9BA0, vtable 0x3AAE28).
extern CStateMachine g_saveFlow;        // 0x003F9BA0
// MERGE ITEM (include/game/raceobj.h): both live in the game object g_race (0x4A71A0).
extern CSaveDevice   g_saveDevice;      // 0x004D13C0 (g_race+0x2A220)
extern int           g_saveMode;        // 0x004D1FC0 (g_race+0x2AE20)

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

#endif
