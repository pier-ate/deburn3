// Stand-ins for 0xA80F0 (online_004): the help box layout globals and 0xCED80.
#include "frontend/online/screens_online_004.h"
#include "frontend/C_vt_003AB5A8.h"
#include "core/conv.h"
CVec2 g_fe_406C60, g_fe_406C68, g_fe_406C70, g_fe_406C78;
void *volatile g_a80f0Escape[] = { &g_fe_406C60, &g_fe_406C68, &g_fe_406C70, &g_fe_406C78 };
static void (*volatile g_a80f0Clob)();
static volatile int g_a80f0Sink[4];
// 0xCED80: this, a and b on the stack, flag=AL, ret 0xC.
void C_vt_003AB5A8::Func_CED80B(unsigned char flag, bool a, bool b)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(b);
    g_a80f0Sink[0] = flag;
    g_a80f0Clob();
    g_a80f0Sink[1] = a + b;
}
