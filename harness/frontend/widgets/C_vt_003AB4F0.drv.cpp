// Harness driver for src/frontend/widgets/C_vt_003AB4F0.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_ALLOC
#include "widget_standins.h"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)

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
#include "app/feloader.h"
#include "frontend/femisc.h"
#include "frontend/fesprite.h"
CFeLoader g_feLoader;
int g_fe_4D4244;
bool g_feFlag_55927D;
CFeCamera g_feCamera;
float g_fe_56FD0C, g_fe_56FD20, g_fe_56FD54, g_fe_56FD64, g_fe_56FDA8, g_fe_56FDC4, g_fe_56FE18, g_fe_56FDCC;
CVec2 g_fe_56FD68, g_fe_56FD70;
int g_fe_56FD98[4], g_fe_56FDB0[4], g_fe_56FD30[4], g_fe_56FE08[4];
void *volatile g_escape4F0b[] = { &g_feFlag_55927D, &g_feLoader, &g_fe_4D4244, &g_fe_56FD0C, &g_fe_56FD20, &g_fe_56FD54, &g_fe_56FD64, &g_fe_56FDA8, &g_fe_56FDC4, &g_fe_56FE18, &g_fe_56FDCC, &g_fe_56FD68, &g_fe_56FD70, g_fe_56FD98, g_fe_56FDB0, g_fe_56FD30, g_fe_56FE08 };
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx) { g_feSink[8] = (int)spr; }
void DrawFeQuadIcon90(CFeQuad *quad, void *ctx) { ASM_OPAQUE(); g_feSink[9] = (int)quad; }
// 0x14FB0 LoadMovie (this on the stack, ret 4) and 0x151D0 StreamReady (this=ESI).
bool CFeLoader::LoadMovie() { CONV_STACK_THIS(); g_feClob(); return g_feSink[10] != 0; }
bool CFeLoader::StreamReady() { g_feSink[11] = (int)this; g_feClob(); return g_feSink[12] != 0; }
// 0x1C57C0 Setup: this=ESI, out=EAX, size=ECX, pivot=EDI, anchor/colour on the stack (ret 8).
void CFeCamera::Setup(CFeSpriteDef *out, const CVec2 *size, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot)
{
    CONV_STACK(anchor);
    CONV_STACK(colour);
    g_feSink[13] = (int)out + (int)size + (int)pivot;
    g_feClob();
    g_feSink[14] = (int)this + (int)anchor;
}
int g_feTextureId;
float g_fe_56FD1C, g_fe_56FD78, g_fe_56FDD8, g_fe_56FDEC, g_fe_56FDFC;
CTexture *g_feTexture464660;
CVec4 g_fe_557970;
CVec4 g_fe_406670, g_fe_406680;
float g_fe_56FD48, g_fe_56FDE4, g_fe_56FDE8, g_fe_56FD58;
CTexture *g_feTexture464658;
char g_feCameraTarget[16];
void *volatile g_escape4F0[] = { &g_fe_56FD1C, &g_fe_56FD78, &g_fe_56FDD8, &g_fe_56FDEC, &g_fe_56FDFC, &g_feTexture464660, &g_fe_557970, &g_feTextureId, &g_fe_406680, &g_fe_56FD48, &g_fe_56FDE4, &g_fe_56FDE8, &g_fe_56FD58, &g_feTexture464658, &g_feCameraTarget };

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
    g_widget.Slot0(g_feSink[6]);
    g_widget.FadeTo((float)g_feSink[7]);
    g_widgetMgr.m_w0000.Close();         // e.g. 0x787C0: this in EAX
}
