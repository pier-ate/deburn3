// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/widgets/bottompanel.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_FREEROOT
#define FE_ALLOC
#include "widget_standins.h"
#include "common/align.h"
#include "frontend/barsprites.h"
#include "vehicle/snapshotbuffer.h"
#include "app/feloader.h"

void *volatile g_escape4A0[] = { &g_frontEndShared.m_phase, &g_session, &g_frontEnd, &g_frontEndShared.m_spritePool.m_rootNode, &g_frontEndShared.m_nextLayer, &g_frontEndShared.m_widgets, &g_frontEndShared.m_progress };
CB3PromptBarComponent g_widget;
CB3PromptsComponent g_widget5D0;

// 0xFA780 SetupPanel (real body; matched in render/panelsprite).
void DrawFePanel(CFeSpriteDef *spr, void *ctx) { g_feSink[1] = (int)spr + (int)ctx; }
void CFeSpriteSetup::SetupPanel(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size)
{
    invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = g_frontEndShared.m_white;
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
