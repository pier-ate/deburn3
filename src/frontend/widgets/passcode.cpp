// The box for a code of four characters at the online sign-in (g_widgetMgr+0x7634), probably the pass code of Xbox Live. The
// first two functions are in truth those of the scrolling text box (CB3PageTextComponent, scrolltext.cpp): every caller
// passes g_widgetMgr.m_pageText, whose text is where this class has m_panel and whose bar is where it has m_extra.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/smallranges.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include <math.h>
#include "core/rdataconst.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "render/graphicsmgr.h"

// FUNCTION: 0x000d06b0
// Takes the bar of the scrolling text box away.
void CB3PassCodeComponent::FreeExtra()
{
    if (m_extra) {
        g_feFade.m_texDict.Free(m_layer + 1, m_extra);
        m_extra = 0;
    }
}

// FUNCTION: 0x000d06d0
// How many lines the text of the scrolling text box has; a line is 27 pixels high.
int CB3PassCodeComponent::NumRows()
{
    return (int)ceil(m_panel->size.y * (1.0f / 27.0f));
}

// FUNCTION: 0x000d06f0
bool CB3PassCodeComponent::Init()
{
    int layer = m_layer;
    m_active = true;
    m_0B = false;
    int root = g_feFade.m_texDict.m_textureId;

    CFeSpriteDef *panel = g_feFade.m_texDict.Alloc(root, layer);
    m_panel = panel;
    CVec2 size(k120, 40.0f);
    CVec2 pivot(0.5f, 0.5f);
    CVec2 anchor(k320, 290.0f);
    panel->SetupText(&anchor, &pivot, &size, FEBOX_FILL | FEBOX_BEVEL, 0.0f);

    // Lay the text out at its widest, then blank it.
    for (int i = 0; i < 4; i++)
        m_text.c[i] = '*';
    m_text.c[4] = 0;
    m_numTyped = 0;
    int textLayer = m_layer + 1;
    CFeSpriteDef *text = g_feFade.m_texDict.Alloc(root, textLayer);
    m_textSprite = text;
    CVec2 textPivot(0.5f, 0.5f);
    CVec2 textAnchor(k320, 290.0f);
    text->SetupFontText(50.0f, g_graphicsManager.m_font, &textAnchor, &textPivot, &g_feFade.colour, m_text.c, g_2dTextDrawB[1]);
    CFeTextScale scale = { 2.0f / text->size.x, 2.0f / text->size.y };
    text->textScale = scale;
    for (int i = 0; i < 4; i++)
        m_text.c[i] = ' ';
    return true;
}

// FUNCTION: 0x000d0820
void CB3PassCodeComponent::Release()
{
    g_feFade.m_texDict.Free(m_layer, m_panel);
    m_panel = 0;
    g_feFade.m_texDict.Free(m_layer + 1, m_textSprite);
    m_active = false;
}
