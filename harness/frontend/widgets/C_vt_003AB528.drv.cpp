// Harness driver for src/frontend/widgets/C_vt_003AB528.cpp.
#include "frontend/widgets/feheap.standins.h"
#include "frontend/C_vt_003AB528.h"
#include "frontend/C_vt_003AB4C8.h"

int C_vt_003AB528::Slot0(int arg) { return arg; }
int C_vt_003AB4C8::Slot0(int arg) { return arg; }
void C_vt_003AB4C8::Release() { g_sink++; }

C_vt_003AB528 g_w528;
struct CMgrStub { char m_pad[0xB9C]; C_vt_003AB4C8 m_w4C8; } g_mgr;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    g_mgr.m_w4C8.Init();                // 0x60784: lea eax,[edi+0xB9C]; call
    w->Release();
}
