// Harness driver for src/frontend/widgets/C_vt_003AB500.cpp.
#define FE_WIDGETMGR
#include "frontend/widgets/widget_standins.h"
#include "frontend/fetext.h"

void C_vt_003AB500::Slot0(int arg) { g_feSink[0] = arg; }
void C_vt_003AB500::Release() {}
C_vt_003AB500 g_w500;
void C_vt_003AB520::Slot0(int arg) { g_feSink[7] = arg; }
void C_vt_003AB520::Release() {}
C_vt_003AB520 g_w520;
int g_feNextLayer;
CFeWidget *g_feWidgets;

// g_fe_57198C: defined in src/frontend/widgets/C_vt_003AB500.cpp (tools/datadefs.py)
// g_fe_571A54: defined in src/frontend/widgets/C_vt_003AB500.cpp (tools/datadefs.py)
CFeTexDict g_feTexDict;
float g_fe_557A60;
char  g_feCameraTarget[16];
CTextBank *g_textBank;
CFeFade g_feFade;
CFeStringPool g_feStrings;
void *volatile g_escape500[] = { &g_fe_57198C, &g_fe_571A54, &g_feWidgets, &g_feNextLayer };

static void CallerA(int type, float f, int flag)
{
    FE_ALIGNED_FRAME();
    g_w500.SetItemsOfType(type, f, flag);
    g_w500.CentreItemY(type, f);
    g_w500.Func_E6C40(type, flag, (CFeSpriteDef *)g_feWidgets, flag + 1);
    g_w500.Func_E5B10(type, flag, 7, (CFeSpriteDef *)g_feWidgets, (CFeSpriteDef *)g_feTexDict.m_layers);
}
static void CallerB(int type, float f, int flag)
{
    FE_ALIGNED_FRAME();
    g_w500.CentreItemY(flag, f);
    g_w500.SetItemsOfType(flag, f, type);
}
extern "C" __declspec(dllexport) void HarnessEntry(int type, float f, int flag)
{
    FE_ALIGNED_FRAME();
    CallerA(type, f, flag);
    CallerB(type, f, flag);
    CFeFrontEnd *fe = (CFeFrontEnd *)&g_feFade;
    g_feSink[1] = (int)fe->AddTime(f);
    g_feSink[2] = (int)fe->AddMoney(type);
    g_feSink[3] = FeTextIdForType(type);
    g_feSink[4] = FeTextIdForFlag(flag);
    g_w500.Func_E5390();
    g_w500.Func_E6C40(type, flag, (CFeSpriteDef *)g_feWidgets, f > 1.0f ? 3 : 4);
    g_w500.Func_E5B10(type, flag, 7, (CFeSpriteDef *)g_feWidgets, (CFeSpriteDef *)g_feTexDict.m_layers);
    g_w500.SetItemsOfType(type, f, flag);
    g_w500.SetCameraTarget();
    g_w500.CentreItemY(type, f);
    g_w520.Init();
}
