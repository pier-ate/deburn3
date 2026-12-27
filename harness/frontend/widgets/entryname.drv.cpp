// Harness driver for src/frontend/widgets/entryname.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_FONTTEXT
#define FE_FONTTEXT_GAMEBODY
#include "widget_standins.h"
#include "core/rdataconst.h"
extern const float g_k3A1A00 = 120.0f;


CB3ItemNameComponent g_caption;
extern "C" __declspec(dllexport) void HarnessEntry(int arg)
{
    CFeWidget *w = &g_caption;
    w->UpdateFrame(arg);
    w->Release();
}
