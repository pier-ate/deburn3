// Stand-in for src/frontend/online/eatos.cpp's Func_8E8D0 (p490_fe): 0xF0CB0 C_vt_003AB4C8::SetItemOn,
// this=EDX, item=ECX, on on the stack, ret 4 (same shape as the C_vt_003ABECC stand-in).
#include "frontend/online/screens_eatos.h"
#include "frontend/C_vt_003AB4C8.h"
#include "common/conv.h"
#include "common/pin.h"

static volatile int g_e8Sink[4];
static void (*volatile g_e8Clob)();
static void __fastcall E8SinkFast2(int a, int b) { g_e8Sink[0] = a + b; g_e8Clob(); }
PIN_FUNC(E8SinkFast2);
void C_vt_003AB4C8::SetItemOn(int item, bool on)
{
    CONV_STACK(on);
    E8SinkFast2(item, (int)this);
    g_e8Sink[1] = on;
}
