// Harness driver for src/frontend/widgets/C_vt_003AB480.cpp.
#include "frontend/C_vt_003AB480.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"
#include "frontend/screenmgr.h"

float g_fe_557A60;
int   g_feScreenPhase;
void *volatile g_escape480[] = { &g_fe_557A60, &g_feScreenPhase };

void C_vt_003AB480::Release() { g_feSink[5] = m_layer; }
C_vt_003AB480 g_w480;
struct CMgrStub { char pad[0x5AD0]; C_vt_003AB480 w; };
extern CMgrStub g_mgr480;
CMgrStub g_mgr480;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int dt)
{
    g_mgr480.w.Init();                  // 0x60A60: lea ecx,[edi+0x5AD0]; call
    w->Slot0(dt);
}
