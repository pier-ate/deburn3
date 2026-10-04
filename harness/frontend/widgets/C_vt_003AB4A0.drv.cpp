// Harness driver for src/frontend/widgets/C_vt_003AB4A0.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_FREEROOT
#define FE_ALLOC
#include "widget_standins.h"
#include "common/align.h"
#include "net/fesprites.h"
#include "vehicle/netsnapshot.h"
#include "app/feloader.h"

int g_feTextureId;
int g_feScreenPhase;
CSnapSession *g_session;
CFeLoader g_feLoader;
CVec4 g_feWhite;
void *volatile g_escape4A0[] = { &g_feScreenPhase, &g_session, &g_feLoader, &g_feTextureId };
void C_vt_003AB4A0::Slot0(int arg) { g_feClob(); }   // elsewhere in the TU
C_vt_003AB4A0 g_widget;

// 0xFA780 SetupPanel (real body; matched in net_002).
void DrawFePanel(CFeSpriteDef *spr, void *ctx) { g_feSink[1] = (int)spr + (int)ctx; }
void CFeSpriteSetup::SetupPanel(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size)
{
    invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = g_feWhite;
    draw = DrawFePanel;
}
// 0xD3CB0 (dst=EAX, src=ECX; a leaf using EDX).
void FeCopySprite(CFeSpriteDef *dst, const CFeSpriteDef *src)
{
    dst->m_28 = 0;
    dst->m_2C = src->m_2C;
    dst->colour = src->colour;
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
    ALIGN_PROVIDER();
    g_widget.Refresh();
}
