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

void *volatile g_escape4A0[] = { &g_feFade.m_phase, &g_session, &g_frontEnd, &g_feFade.m_texDict.m_textureId, &g_feFade.m_nextLayer, &g_feFade.m_widgets, &g_feFade.m_progress };
C_vt_003AB4A0 g_widget;
void CB3PromptsComponent::Slot0(int arg) { g_feClob(); }
void CB3PromptsComponent::Release() { g_feClob(); }
CB3PromptsComponent g_widget5D0;

// 0xFA780 SetupPanel (real body; matched in net_002).
void DrawFePanel(CFeSpriteDef *spr, void *ctx) { g_feSink[1] = (int)spr + (int)ctx; }
void CFeSpriteSetup::SetupPanel(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size)
{
    invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = g_feFade.m_white;
    draw = DrawFePanel;
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
    ALIGN_PROVIDER();
    g_widget.Refresh();
    g_widget5D0.Init();
}
