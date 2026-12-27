// The two state machines that load and save the profile (their states: gamemodes/savestate.h). game/savegame.h has
// other views of the same two objects, CMemCardMasterView and CMemCardSlaveView.
#ifndef GAMEMODES_SAVEFLOW_H
#define GAMEMODES_SAVEFLOW_H

#include "cg1/statemachine.h"

// g_memCardSlave (0x003F9A30), vtable 0x3AAE00 (src/gamemodes/saveflow.cpp).
class CB3MemCardSlaveFSM : public CStateMachine
{
public:
    virtual void Init(int context, const CStateEntry *table, CStateClock *clock);  // 0x22660 (thiscall, ret 0xC)
};

// g_memCardMaster (0x003F9BA0), vtable 0x3AAE28 (src/gamemodes/gamemode.cpp).
class CB3MemCardMasterFSM : public CStateMachine
{
public:
    virtual void Init(int context, const CStateEntry *table, CStateClock *clock);  // 0x22EF0 (thiscall, ret 0xC)
};

#endif
