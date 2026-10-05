// Harness driver for src/frontend/widgets/C_vt_003AB478.cpp.
#include "frontend/C_vt_003AB478.h"
#include "frontend/femisc.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"

int g_fe_4D4244;

// 0xB9180 stand-in: this=EDI (kept), plain ret; calls out.
void C_vt_003AB478::Layout()
{
    int *p = (int *)this;
    g_feSink[4] = 1;
    g_feClob();
    g_feSink[5] = p[1];
    for (int i = 0; i < 4; i++) {
        g_feClob();
        g_feSink[6] = p[i];
    }
}
void C_vt_003AB478::Release() { g_feSink[7] = m_layer; }
// 0xB8BC0 stand-in: this=EAX, realigns (16-class local), leaf.
void C_vt_003AB478::Func_B8BC0()
{
    CVec4 v;
    g_feSink[3] = (int)this;
    g_feClob();
    *(CVec4 *volatile *)&g_feSink[2] = &v;
}
float g_fe_56FCA4;
#include "render/trails.h"
CTrailDef g_trailDefs[7];
void *volatile g_trailEsc[] = { g_trailDefs, &g_fe_56FCA4 };
C_vt_003AB478 g_w478;

static __declspec(noinline) void CallSetup() { g_w478.Setup(g_feSink[0], g_feSink[1]); }

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int dt)
{
    w->Slot0(dt);
    g_w478.Init();
    CallSetup();
}
