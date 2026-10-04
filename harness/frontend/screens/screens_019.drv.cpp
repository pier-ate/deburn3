// Harness driver for src/frontend/screens/screens_019.cpp.
#define SS_R7B
#define SS_GLOBALS
#define SS_FADE
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#include "screen_standins.h"
#include "core/textbank.h"

// 0x189C0 ResetSaveFlows: no arguments, calls out.
void ResetSaveFlows() { g_ssSink[0]++; g_ssClob(); }

// 0xB9620 C_vt_003AB4F0::Open (this and mode on the stack, ret 8; aligned callee).
bool C_vt_003AB4F0::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_ssClob();
    m_style = (char)mode;
    return true;
}
// 0xD0890 C_vt_003AB538::Func_D0890: this=EBX, flag=CL, four arguments on the stack, ret 0x10.
void C_vt_003AB538::Func_D0890(bool flag, int a, const unsigned short *text, int b, int c)
{
    ALIGN_NEED();
    CONV_STACK(a);
    CONV_STACK(text);
    CONV_STACK(b);
    CONV_STACK(c);
    int p = g_ssSink[8];
    int q = g_ssSink[9];
    m_active = true;
    m_0B = false;
    g_ssSink[1] = 1 << flag;
    g_ssClob();
    g_ssSink[2] = a + (int)text + b + c + p + q;
    g_ssClob();
    g_ssSink[10] = p * q + (int)this;
    g_ssSink[11] = p + q;
    g_ssSink[12] = p - q;
}

void C_vt_003AC0E8::Slot0() { g_ssClob(); }
C_vt_003AC0E8 g_screen;
C_vt_003ABE5C g_screen5C;
void C_vt_003ABE5C::Slot0() {}
void C_vt_003ABE5C::Slot1() {}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
    s->Slot1();
    g_screen5C.Activate();      // 0x69141: push 0x55AB60
}
