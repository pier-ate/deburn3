// Harness driver for src/frontend/widgets/C_vt_003AB4B0.cpp.
#include "frontend/C_vt_003AB4B0.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"
#include "frontend/screenmgr.h"

CVec4 g_feWhite;
float g_fe_557A60;
int   g_feScreenPhase;
void *volatile g_escape4B0[] = { &g_feWhite, &g_fe_557A60, &g_feScreenPhase };

// 0xC4450 stand-in: this=EAX, dt on the stack, ret 4; calls nothing but uses XMM registers.
void C_vt_003AB4B0::Animate(int dt)
{
    CONV_STACK(dt);
    m_time = m_time + 1.0f;
    g_feSink[4] = dt;
}

C_vt_003AB4B0 g_w4B0;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int dt)
{
    w->Slot0(dt);
    w->Release();
}
