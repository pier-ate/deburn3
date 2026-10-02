// Front-end widget C_vt_003AB5C8 (config/tu_split.csv tu 311, 0xD2C40-0xD3AF0, .CRT$XCU segment
// 296: headers H1 H2 H3 H5 H4 H6): a 3 x 3 grid of labelled settings. (W4D)
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "frontend/C_vt_003AB5D8.h"     // CFeSprite

// This TU's own layout statics (0x571130-0x571174; .CRT$XCU initialisers).
static float kPanelWidth  = 368.0f;     // 0x571154
static float kPanelHeight = 240.0f;     // 0x571130
static float kPanelX      = 240.0f;     // 0x57119C
static float kPanelY      = 96.0f;      // 0x571170
static CVec2 s_titlePos(0.0f, 76.0f);   // 0x407D60

extern struct CTexture *g_feSettingsTexture;    // 0x00464600

// FUNCTION: 0x000d2c40 (NONMATCHING the game's frame is `push ebp; mov ebp,esp` with no `and esp,-8` (its only caller, 0xD3590, is not decompiled so the harness can't give it an aligned caller); the body order also differs: texture is loaded with the root before the first Alloc; tried: CVec2f locals, aligned dummy callers)
// Builds the panel (a textured quad) and the title above it.
void C_vt_003AB5C8::BuildPanel()
{
    int root = g_feTextureId;
    CTexture *texture = g_feSettingsTexture;
    CFeSprite *panel = (CFeSprite *)g_feTexDict.Alloc(m_layer, root);
    CVec2 size(kPanelWidth, kPanelHeight);
    CVec2 pos(kPanelX, kPanelY);
    CVec2 uv0(0.0f, 0.0f);
    CVec2 uv1(1.0f, 1.0f);
    CVec2 pivot(0.0f, 0.0f);
    m_panel = panel;
    panel->SetImage(&pos, &pivot, &size, &g_feWhite, texture, &uv0, &uv1, 0);
    CFeSprite *title = (CFeSprite *)g_feTexDict.Alloc(m_layer + 2, root);
    m_title = title;
    pivot = CVec2(1.0f, 0.0f);
    title->SetText(&s_titlePos, &g_feTextColour, &g_feTextColour2, 26.0f, 1.5f, 0x21, 3.4028235e38f,
                   &pivot, g_textBank->strings[0x9AB]);
}

// FUNCTION: 0x000d3860
// Frees the entry sprites.
void C_vt_003AB5C8::FreeSprites()
{
    for (int i = 0; i < 3; i++) {
        if (m_a[i]) {
            g_feTexDict.FreeInline(m_a[i], m_layer + 1);
            m_a[i] = 0;
        }
        if (m_b[i]) {
            g_feTexDict.FreeInline(m_b[i], m_layer + 1);
            m_b[i] = 0;
        }
        if (m_c[i]) {
            g_feTexDict.FreeInline(m_c[i], m_layer + 1);
            m_c[i] = 0;
        }
        if (m_d[i]) {
            g_feTexDict.FreeInline(m_d[i], m_layer + 2);
            m_d[i] = 0;
        }
        if (m_f[i]) {
            g_feTexDict.FreeInline(m_f[i], m_layer + 2);
            m_f[i] = 0;
        }
        if (m_g[i]) {
            g_feTexDict.FreeInline(m_g[i], m_layer + 2);
            m_g[i] = 0;
        }
    }
}

// FUNCTION: 0x000d3a80
void C_vt_003AB5C8::Release()
{
    m_active = false;
    if (m_panel) {
        g_feTexDict.Free(m_panel, m_layer);
        m_panel = 0;
    }
    if (m_title) {
        g_feTexDict.Free(m_title, m_layer + 2);
        m_title = 0;
    }
    FreeSprites();
}

// FUNCTION: 0x000d3ad0 (NONMATCHING the game reserves a 4-byte slot (`push ecx`) before saving EBX; tried: a dead address-taken local)
void C_vt_003AB5C8::SetValue(int v)
{
    FreeSprites();
    m_current = v;
    Layout();
}
