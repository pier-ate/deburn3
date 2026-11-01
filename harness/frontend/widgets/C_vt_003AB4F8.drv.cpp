// Harness driver for src/frontend/widgets/C_vt_003AB4F8.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_FONTTEXT
#define FE_FONTTEXT_GAMEBODY
#include "widget_standins.h"
#include "core/rdataconst.h"
extern const float g_k3A1A00 = 120.0f;

int   g_feScreenPhase;
CVec4 g_feCaptionColour;

C_vt_003AB4F8 g_caption;
extern "C" __declspec(dllexport) void HarnessEntry(int arg)
{
    CFeWidget *w = &g_caption;
    w->Slot0(arg);
    w->Release();
}
