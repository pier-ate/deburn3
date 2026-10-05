// Harness driver for src/frontend/widgets/C_vt_003AB4F0.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_ALLOC
#include "widget_standins.h"

void C_vt_003AB4F0::Slot0(int arg) { g_feClob(); }   // 0xBA6A0
// 0xBA990 Close stand-in: this in EAX, copied to ESI (the game frees its sprites in a row).
void C_vt_003AB4F0::Close()
{
    g_feSink[0] = m_layer;
    g_feClob();
    g_feSink[1] = m_handle;
    g_feSink[4] = m_layer;
    for (int i = 0, n = g_feSink[2], k = g_feSink[5]; i < n; i++) {   // reuses the callee-saved homes
        g_feClob();
        g_feSink[3] = i + n + k;
    }
}
C_vt_003AB4F0 g_widget;
int g_feTextureId;
float g_fe_56FD1C, g_fe_56FD78, g_fe_56FDD8, g_fe_56FDEC, g_fe_56FDFC;
CTexture *g_feTexture464660;
CVec4 g_fe_557970;
CVec4 g_fe_406670, g_fe_406680;
float g_fe_56FD48, g_fe_56FDE4, g_fe_56FDE8, g_fe_56FD58;
CTexture *g_feTexture464658;
char g_feCameraTarget[16];
void *volatile g_escape4F0[] = { &g_fe_56FD1C, &g_fe_56FD78, &g_fe_56FDD8, &g_fe_56FDEC, &g_fe_56FDFC, &g_feTexture464660, &g_fe_557970, &g_feTextureId, &g_fe_406670, &g_fe_406680, &g_fe_56FD48, &g_fe_56FDE4, &g_fe_56FDE8, &g_fe_56FD58, &g_feTexture464658, &g_feCameraTarget };

// 0x1C1930 Draw2DSprite and 0x1C19A0 CFeSprite::SetImage (the real body).
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_feSink[7] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"

// The game's callers hold 8-aligned locals (realign16 frames).
static __declspec(noinline) void AlignedCaller()
{
    FE_ALIGNED_FRAME();
    g_widget.Update();
    g_widget.Start(g_feSink[6]);
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
    AlignedCaller();
    g_widgetMgr.m_w0000.Close();         // e.g. 0x787C0: this in EAX
}
