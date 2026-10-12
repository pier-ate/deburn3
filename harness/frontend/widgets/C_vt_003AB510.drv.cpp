// Harness driver for src/frontend/widgets/C_vt_003AB510.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
extern const float g_k39BF24 = 3.1415927f;  // 0x0039BF24 (rdataconst.h)
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_FREEROOT
#include "widget_standins.h"

C_vt_003AB510 g_widget;
float g_fe_4088DC, g_fe_571F40;
char g_feCameraTarget[16];              // 0x00557990
int g_feScreenPhase;                    // 0x00557A64
float g_fe_557A60;                      // 0x00557A60
float g_audioTime;                      // 0x004AE200
void *volatile g_escape510[] = { &g_fe_571F40, g_feCameraTarget, &g_feScreenPhase, &g_fe_557A60, &g_audioTime };

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
    g_widget.Func_EE710();              // 0x8D790: this=EBX
    g_widget.Func_EEF50(g_fe_4088DC);
    w->Slot0(0);
}
