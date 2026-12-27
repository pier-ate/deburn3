// Harness driver for src/frontend/widgets/buddydisplay.cpp.
#include "frontend/buddydisplay.h"
#define FE_W3B_SET
#define FE_SETUPTEXT
#include "frontend/widgets/widget_standins.h"
#include "common/align.h"
#include "common/pin.h"

typedef bool (CB3BuddyDisplayComponent::*PFN560_BC490)(char *);
PIN_METHOD(CB3BuddyDisplayComponent, GetSelectedName, PFN560_BC490);

CB3BuddyDisplayComponent g_w560;
bool g_w560Sink;
volatile int g_w560Buf;

// Unit data the widget code loads as floats (not const: LTCG would fold a known initializer).
extern "C" {
float g_k3A7F34 = 10.0f;
float D_003B03FC = 9.0f;
float D_003B168C = 1.0f;
float D_003959A8 = 155.0f;
}
// Keeps the data above alive in the link (LTCG drops driver globals the code never reads).
void *volatile g_w560Keep[] = { (void *)&g_k3A7F34, (void *)&D_003B03FC, (void *)&D_003B168C, (void *)&D_003959A8 };

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w)
{
    w->Release();
    CB3BuddyDisplayComponent *p = &g_w560;
    char name[16];
    p->Prepare(g_w560Buf);
    w->UpdateFrame(1);
    g_w560Sink = p->GetSelectedName(name);
    ALIGN_PROVIDER();
    g_w560Sink = p->UpdateCursor();
}
