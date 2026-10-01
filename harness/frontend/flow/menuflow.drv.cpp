// Harness driver for src/frontend/flow/menuflow.cpp.
#include "frontend/menuflow.h"

// The CStateMachine base (0x1B4170-0x1B42E0) is the matched src/cg1/fs/statemachine.cpp, linked
// as an extra stand-in (menuflow.statemachine.cpp). Slot 2 (0x15570) is owned by the game-object
// TU: send STATEMSG_UPDATE to the current state.
void CStateMachine::Update()
{
    if (m_current)
        m_current->OnMessage(STATEMSG_UPDATE, m_context, 0, 0);
}

// Stand-ins for the menu states (src/frontend/flow/ TUs).
void C_vt_003AC160::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC148::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC118::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC100::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC12C::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1F0::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1D4::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1B8::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC178::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC16C::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC150::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC13C::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC124::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC110::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1FC::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1E8::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1D8::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1C4::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC15C::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC11C::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC104::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1F4::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1D0::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1BC::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC138::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC114::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC200::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1EC::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1DC::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1C0::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC134::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1AC::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC184::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC174::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC168::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC158::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC140::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC120::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC10C::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1F8::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1E0::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1C8::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1B4::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1A4::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1E4::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC164::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1A8::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC144::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC17C::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC170::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC128::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC108::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1CC::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC180::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC154::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC130::OnMessage(int msg, int a, int b, int c) {}
void C_vt_003AC1B0::OnMessage(int msg, int a, int b, int c) {}

extern "C" int __cdecl _purecall() { return 0; }

// The game constructs g_menuFlow from its .CRT$XCU initialiser (0x26B320: mov eax,0x567170; jmp 0x64230);
// Init and GetStates are only reached through the vtable.
extern "C" __declspec(dllexport) void HarnessEntry(int a, CStateClock *b)
{
    CMenuFlow *flow = &g_menuFlow;
    flow->Init(a, flow->GetStates(), b);
}
