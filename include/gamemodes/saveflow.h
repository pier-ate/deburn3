// The two state machines that load and save the profile (their states: gamemodes/savestate.h). Most files declare the two
// objects as plain CStateMachines.
#ifndef GAMEMODES_SAVEFLOW_H
#define GAMEMODES_SAVEFLOW_H

#include "cg1/statemachine.h"

// Does the single steps with the save device (find it, check, write, read, format) and reports each to the master.
// g_memCardSlave (0x003F9A30), vtable 0x3AAE00 (Init: src/gamemodes/saveflow.cpp; the states: src/profile/profiles.cpp and
// src/gamemodes/saveformatstate.cpp).
class CB3MemCardSlaveFSM : public CStateMachine
{
public:
    // Both Inits enter the idle state at once; CStateMachine::Init leaves a machine without a state.
    virtual void Init(int context, const CStateEntry *table, CStateClock *clock);  // 0x22660 (thiscall, ret 0xC)
};

// The task that runs (load, save ..): puts the slave's steps together and tells the menu flow how it goes.
// g_memCardMaster (0x003F9BA0), vtable 0x3AAE28 (Init: src/gamemodes/memorymanagerxbox.cpp; the states: src/gamemodes/saveflow.cpp).
class CB3MemCardMasterFSM : public CStateMachine
{
public:
    virtual void Init(int context, const CStateEntry *table, CStateClock *clock);  // 0x22EF0 (thiscall, ret 0xC)
};

#endif
