// Harness driver for src/frontend/widgets/C_vt_003AB4E0.cpp.
#include "frontend/C_vt_003AB4E0.h"
#define FE_W3B_SET
#include "frontend/widgets/widget_standins.h"
#include "frontend/screenmgr.h"

int g_feScreenPhase;

void C_vt_003AB4E0::Release() { g_feSink[6] = m_layer; }
C_vt_003AB4E0 g_w4E0;

extern "C" __declspec(dllexport) int HarnessEntry(CFeWidget *w, int dt)
{
    w->Slot0(dt);
    C_vt_003AB4E0 *x = &g_w4E0;
    int r = 0;
    if (x->CanStepForward()) r += 1;
    if (x->CanStepBack()) r += 2;
    if (x->CanPageBack()) r += 4;
    x->BeginStepBack();
    return r + x->EntryFlag(dt);
}
