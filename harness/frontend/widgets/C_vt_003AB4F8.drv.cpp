// Harness driver for src/frontend/widgets/C_vt_003AB4F8.cpp.
#define W3A_WIDGETMGR
#define W3A_FEFREE
#define W3A_FONTTEXT
#include "w3a_standins.h"

int   g_feScreenPhase;
CVec4 g_feCaptionColour;

C_vt_003AB4F8 g_caption;
extern "C" __declspec(dllexport) void HarnessEntry(int arg)
{
    CFeWidget *w = &g_caption;
    w->Slot0(arg);
    w->Release();
}
