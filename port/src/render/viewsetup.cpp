// PC port partial override of src/render/viewsetup.cpp (docs/research/pc-port.md "Port build": a partial override
// includes the src/ TU through PORT_ORIGINAL_TU; "Ultrawide: Widescreen Fill").
//
// CGraphicsManager::SetView 0x2F380 and SetSplitViews 0x2F480 give the views their shape (ratio, view-window scale)
// from m_widescreen. Widescreen Fill widens them to the display's aspect, which a member defined here cannot do: the
// class declares SetView / SetSplitViews once, in include/render/graphicsmgr.h. So the original bodies are renamed
// in this TU only (the macros rename the class's declarations, the definitions and InitViewsAndFonts' own SetView(0)
// call, which runs once at start-up and is caught by the per-frame pass), and port/render/wideviews.cpp defines the
// real members: each calls the original through the forwarders below, then applies Fill.
//
// The PAL release's loading screen (PAL 0x2F750) says LOADING in four languages between its two rules, which its default.xbe
// has further apart. RenderLoadingFrame's is the only DrawFontString of this file.
#define SetView(view) SetView_Xbox(view)
#define SetSplitViews() SetSplitViews_Xbox()
#include "cg1/fenode.h"
#include <port/region.h>
static void LoadingText(CFont *font, const wchar_t *text, float x, float y, float size, const float *colour);
#define DrawFontString LoadingText
#include PORT_ORIGINAL_TU
#undef SetView
#undef SetSplitViews
#undef DrawFontString

static void LoadingText(CFont *font, const wchar_t *text, float x, float y, float size, const float *colour)
{
    if (!PortIsPal()) {
        DrawFontString(font, text, x, y, size, colour);
        return;
    }
    static const wchar_t *const kTexts[4] = { L"LOADING", L"LADEN", L"CARGANDO", L"LADDAR" };
    s_loadingRuleY[0] = 155.0f;         // used after the text
    s_loadingRuleY[1] = 360.0f;
    for (int i = 0; i < 4; i++)
        DrawFontString(font, kTexts[i], 320.0f - HudFontTextWidth(font, (const unsigned short *)kTexts[i]) * size * 0.5f,
                       y + (float)(i - 1) * 45.0f, size, colour);
}

void PortSetViewXbox(CGraphicsManager *gm, int view) { gm->SetView_Xbox(view); }
void PortSetSplitViewsXbox(CGraphicsManager *gm) { gm->SetSplitViews_Xbox(); }
