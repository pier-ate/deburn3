// Harness driver for src/frontend/widgets/C_vt_003AB500.cpp.
#define FE_WIDGETMGR
#include "frontend/widgets/widget_standins.h"
#include "frontend/fetext.h"
#include "game/racers.h"
#include "audio/sfxplayer.h"
#include "common/align.h"

void C_vt_003AB500::Release() {}
C_vt_003AB500 g_w500;
void C_vt_003AB520::Slot0(int arg) { g_feSink[7] = arg; }
void C_vt_003AB520::Release() {}
C_vt_003AB520 g_w520;
int g_feNextLayer;
int g_feScreenPhase;
CFeWidget *g_feWidgets;

// g_fe_57198C: defined in src/frontend/widgets/C_vt_003AB500.cpp (tools/datadefs.py)
// g_fe_571A54: defined in src/frontend/widgets/C_vt_003AB500.cpp (tools/datadefs.py)
CFeTexDict g_feTexDict;
float g_fe_557A60;
char  g_feCameraTarget[16];
CTextBank *g_textBank;
CFont *g_font;
CTexture *g_feIconTextures[8];
int g_feIconFlags[8];
float g_fe_571A24;
CFeFade g_feFade;
CFeStringPool g_feStrings;
CRaceObj g_race;
CVec4 g_fe_4A3490;
CSfxPlayer g_sfx;
CTexture *g_feTexture464634, *g_feTexture464650;
CFeUVRect g_feIconUVs[16];
CRaceState g_raceState;
void *volatile g_escape500[] = { &g_fe_57198C, &g_fe_5719D4, &g_fe_571A54, &g_feWidgets, &g_feNextLayer, &g_feScreenPhase, &g_font, g_feIconTextures, g_feIconFlags, &g_fe_571A24, &g_race, &g_raceState, &g_fe_4A3490, &g_sfx, &g_feTexture464634, &g_feTexture464650, g_feIconUVs };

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
static __declspec(noinline) void ProviderE47B0(int index, int slot)
{
    ALIGN_PROVIDER();
    g_w500.Func_E47B0(&g_feIconUVs[slot], index, slot + 1);
    g_w500.Func_E4840(index);
    g_w500.Func_E4990(4, index, slot, (CFeSpriteDef *)g_feWidgets, (CFeSpriteDef *)g_feTexDict.m_layers, g_feIconFlags[0] != 0, g_feIconFlags[1] != 0);
    g_w500.Func_E48E0(index, slot, 2, 410.0f);
}
static __declspec(noinline) void ProviderE6CB0(int a, int b, float f)
{
    g_w500.Func_E6CB0(a, a, b, 0xb, b + 0x9e0);
}
static __declspec(noinline) void ProviderE4410(bool flag, int index)
{
    FeAddPromptSprite(flag, index, &g_w500, 2, 1);
    FeAddPromptSprite(flag, index, &g_w500, 3, 2);
}
static __declspec(noinline) void ProviderE54F0()
{
    ALIGN_PROVIDER();
    g_w500.Func_E54F0();
}
extern "C" __declspec(dllexport) void HarnessEntry(int type, float f, int flag)
{
    FE_ALIGNED_FRAME();
    CallerA(type, f, flag);
    CallerB(type, f, flag);
    g_w500.Func_E78B0(type);
    CFeFrontEnd *fe = (CFeFrontEnd *)&g_feFade;
    g_feSink[1] = (int)fe->AddTime(f);
    g_feSink[2] = (int)fe->AddMoney(type);
    g_feSink[3] = FeTextIdForType(type);
    g_feSink[4] = FeTextIdForFlag(flag);
    g_feSink[5] = FeTextIdForBit(flag);
    g_w500.Func_E5390();
    g_w500.Func_E81C0(flag);
    g_w500.Func_E6C40(type, flag, (CFeSpriteDef *)g_feWidgets, f > 1.0f ? 3 : 4);
    g_w500.Func_E5B10(type, flag, 7, (CFeSpriteDef *)g_feWidgets, (CFeSpriteDef *)g_feTexDict.m_layers);
    g_w500.SetItemsOfType(type, f, flag);
    g_w500.SetCameraTarget();
    g_w500.Func_E7DB0(f, f * 2.0f);
    ProviderE6CB0(type, flag, f);
    g_w500.CentreItemY(type, f);
    g_w520.Init();
    g_w500.Init();
    ProviderE54F0();
    ProviderE4410(flag != 0, type);
    ProviderE47B0(type, flag);
}
