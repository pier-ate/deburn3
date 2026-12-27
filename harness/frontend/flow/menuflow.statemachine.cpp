// The matched CStateMachine base methods (engine services, tu 526) as a stand-in.
#include "../../../src/cg1/fs/statemachine.cpp"

// CB3GameState::OnOptionsResult (0x67670) is decompiled in src/frontend/flow/inevent.cpp; menuflow's harness
// only needs the vtable to resolve, so a stand-in body is enough here.
#include "frontend/menuflow.h"
void CB3GameState::OnOptionsResult(int msg, int a, int b, int c) { (void)msg; (void)a; (void)b; (void)c; }
