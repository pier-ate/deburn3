// Stand-ins for NextSoundtrack (0x84BA0, p203_fe): 0xC97F0 C_vt_003AB490::Release (this=ECX, leaf-ish,
// caller-pop) and 0x84570 (screen on the stack, ret 4).
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "common/conv.h"
#include "core/vec4.h"

static void (*volatile g_nsFp)();
static volatile int g_nsSink[4];

void C_vt_003AB490::Release()
{
    g_nsSink[0] = (int)this;
    g_nsFp();
    g_nsSink[1] = m_layer;
}

void __stdcall Func_84570(C_vt_003ABED4 *screen)
{
    CONV_STACK(screen);
    CVec4 v;                            // 0x84570 has an `and esp,-16` frame
    g_nsSink[3] = (int)&v;
    g_nsSink[2] = (int)screen;
    g_nsFp();
}
