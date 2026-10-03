// The matched CStateMachine base methods (engine services, tu 526) as a stand-in.
#include "../../../src/cg1/fs/statemachine.cpp"

// C_vt_003AC148::Slot1 (0x67670) is decompiled in src/frontend/flow/C_vt_003AC148.cpp; menuflow's harness
// only needs the vtable to resolve, so a stand-in body is enough here.
#include "frontend/menuflow.h"
void C_vt_003AC148::Slot1(int msg, int a, int b, int c) { (void)msg; (void)a; (void)b; (void)c; }
