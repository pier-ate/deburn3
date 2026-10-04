// Harness driver for src/frontend/widgets/C_vt_003AB490.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_FREEROOT
#define FE_ALLOC
#include "widget_standins.h"
#include "common/align.h"

int g_feTextureId;
void C_vt_003AB490::Slot0(int arg) { g_feClob(); }   // elsewhere in the TU
C_vt_003AB490 g_widget;

// 0xC8F10 (both on the stack, ret 8; 8-aligned frame).
void __stdcall FeTitleSetStyle(C_vt_003AB490 *w, int style)
{
    CONV_STACK(w);
    CONV_STACK(style);
    ALIGN_NEED();
    g_feClob();
    g_feSink[2] = style + (int)w;
}
// 0xC9370 (this=ESI, text on the stack, ret 4; 8-aligned frame).
void FeTitleLayoutText(C_vt_003AB490 *w, const unsigned short *text)
{
    CONV_STACK(text);
    ALIGN_NEED();
    g_feClob();
    w->m_10 = 0;
    g_feClob();
    w->m_14 = 0;
    g_feSink[3] = (int)text;
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
    ALIGN_PROVIDER();
    g_widget.SetText(g_feSink[4], (const unsigned short *)g_feSink[5]);
}
