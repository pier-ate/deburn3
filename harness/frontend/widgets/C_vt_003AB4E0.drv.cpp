// Harness driver for src/frontend/widgets/C_vt_003AB4E0.cpp.
#include "frontend/C_vt_003AB4E0.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"
#include "frontend/screenmgr.h"

int g_feScreenPhase;

void C_vt_003AB4E0::Release() { g_feSink[6] = m_layer; }
C_vt_003AB4E0 g_w4E0;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int dt)
{
    w->Slot0(dt);
}
