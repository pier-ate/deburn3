// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/widgets/loadingstrip.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_FREEROOT
#define FE_ALLOC
#define FE_SETUPTEXT
#include "widget_standins.h"
#include "fe_setimage.h"
#include "game/eventrequest.h"
#include "core/textbank.h"
#include "../../../src/frontend/widgets/gradientbar.cpp"        // matched 0xB52A0 CFeBarSprite::Setup

// Globals and stand-ins for Prepare (0xCB5F0).
void DrawFeColouredQuad(const CVec2 *, const CVec2 *, int, const CVec4 *) { g_feClob(); }
void DrawFeSolidQuad(const CVec4 *, const CVec2 *, const CVec2 *, int) { g_feClob(); }   // game order (esc100)
extern const CVec2 kHalfPivot;          // 0x004075D0 (loadingstrip.cpp)
CFeUVRect g_iconRects[16];              // 0x005576B0
CCarSlots g_carSlots;                   // 0x00464018
// h6w: 0xF68E0 CFeSprite::SetText = the real body (0xCB5F0 31 -> MATCH: a stand-in took pos in EDI, the real one on the
// stack, which decides the text block's schedule). What textsprites.cpp needs beyond it stays unresolved.
#include "../../../src/frontend/render/textsprites.cpp"
void Draw2DSprite(CFeSprite *spr, void *ctx) { spr->time = 5.0f; }
void *volatile g_cb5f0Escape[] = { &g_frontEndShared.m_black, (void *)&kHalfPivot, g_iconRects, &g_textBank, &g_carSlots };

CB3LoadingBarComponent g_widget;
CFeListPos    g_list;

extern "C" __declspec(dllexport) void HarnessEntry(CFeListPos *list)
{
    CFeWidget *w = &g_widget;
    w->Release();
    if (list->Prev())                   // 0x8E13B: this in ECX
        g_feClob();
    if (g_list.Next())                  // 0x7A494: this in EAX
        g_feClob();
    if (g_widget.Prepare(1))         // 0x778FF: push 1; mov ebx,&g_widgetMgr.m_w0F08
        g_feClob();
}
