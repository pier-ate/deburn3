// Harness driver for src/frontend/widgets/C_vt_003AB4B0.cpp.
#include "frontend/C_vt_003AB4B0.h"
#define FE_W3B_SET
#define FE_WIDGETMGR
#define FE_TITLETEXT_GAMEBODY   // esc282
#include "frontend/widgets/widget_standins.h"
#include "frontend/screenmgr.h"

CVec4 g_feWhite;
float g_fe_557A60;
int   g_feScreenPhase;
void *volatile g_escape4B0[] = { &g_feWhite, &g_fe_557A60, &g_feScreenPhase };

extern float g_fe_570540;  extern float g_fe_570524;  extern float g_fe_5704E4;  extern float g_fe_5704D8;  extern float g_fe_5704D4;  extern float g_fe_5704C0;  extern float g_fe_5704B8;  extern float g_fe_57049C;
char g_feCameraTarget[16];
void *volatile g_escape4B0b[] = { g_feCameraTarget, &g_fe_5704D4 };

C_vt_003AB4B0 g_w4B0;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int dt)
{
    w->Slot0(dt);
    w->Release();
}

extern "C" __declspec(dllexport) void HarnessEntry2(C_vt_003AB4B0 *w)
{
    w->Func_C4170();
}
