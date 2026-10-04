// Front-end widget C_vt_003AB4C0 (config/tu_split.csv tu 299, 0xC9870-0xCAE70, .CRT$XCU segment
// 284: headers H1 H2 H3 H5 H4 H6). 13 functions; only Release is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB4C0.h"
#include "frontend/fesprite.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "cg1/fenode.h"
#include "core/vec2.h"
#include "core/conv.h"

// FUNCTION: 0x000cad90
// Slot 1: free the sprites and the root node.
void C_vt_003AB4C0::Release()
{
    m_active = false;
    if (m_sprites[0]) {
        g_feTexDict.Free(m_sprites[0], m_layer);
        m_sprites[0] = 0;
    }
    if (m_sprites[1]) {
        g_feTexDict.Free(m_sprites[1], m_layer);
        m_sprites[1] = 0;
    }
    if (m_sprites[3]) {
        g_feTexDict.Free(m_sprites[3], m_layer);
        m_sprites[3] = 0;
    }
    if (m_sprites[2]) {
        g_feTexDict.Free(m_sprites[2], m_layer);
        m_sprites[2] = 0;
    }
    g_feHeapLayers[m_layer].m_0C = 0;
    if (m_root) {
        FeFreeRootSprite(m_root);
        m_root = 0;
    }
}

extern CFeHelpText g_fe_46889C;         // 0x0046889C the single help entry

// FUNCTION: 0x000c9f10
void C_vt_003AB4C0::SetHelpOne(const unsigned short *text, int b, float width)
{
    g_fe_46889C.text = text;
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.list.count = 1;
    SetHelp(&g_fe_46889C, width, &g_fe_46889C.list, b);
}

// FUNCTION: 0x000cae20
void C_vt_003AB4C0::UpdateBounds()
{
    Raw<float>(0x5c) = m_sprites[1]->pos.x;
    Raw<float>(0x60) = m_sprites[2]->pos.x;
    Raw<float>(0x64) = m_sprites[3]->pos.x - m_sprites[1]->size.x - 20.0f;
    Raw<float>(0x68) = m_sprites[0]->size.x + m_sprites[0]->pos.x + 20.0f;
    Raw<bool>(0x6c) = true;
}

// The help box sprite's layout (a text sprite of the 2D library; only what is set here).
struct CFeHelpBox
{
    CVec2                 pos;          // +0x00
    CVec2                 size;         // +0x08
    CVec4                 colour;       // +0x10
    const unsigned short *text;         // +0x20
    float                 m_24;         // +0x24 text offset
    float                 width;        // +0x28 text width
    float                 m_2C;         // +0x2C
    char                  m_30[0x3C - 0x30];
    PFN_FeSpriteDraw      draw;         // +0x3C

    void Setup(const unsigned short *text, bool a, bool b, float c);    // 0x000C9870
};

extern float g_fe_570848;               // 0x00570848
extern float g_fe_570868;               // 0x00570868
extern float g_fe_57087C;               // 0x0057087C
extern CVec4 g_fe_5578B0;               // 0x005578B0 (g_feColourHighlight+0x10)
void DrawHelpBox(CFeSpriteDef *spr, void *ctx);     // 0x000C9990

// FUNCTION: 0x000c9870 (NONMATCHING only the pos temporaries order: the game stores 14.0 (r.y) first and loads 0x570868 after it, we do r.x first; tried: CVec2 center-half, anchor-pivot*size, named off, manual off.y first)
void CFeHelpBox::Setup(const unsigned short *text, bool a, bool b, float c)
{
    CONV_STACK(text);
    CONV_STACK(c);
    CFeHelpBox *box = this;
    float cy = g_fe_570848 + 32.0f;
    CVec2 size(g_fe_57087C, 28.0f);
    float adv = MeasureFontAdvance(g_font, text);
    box->m_2C = c;
    box->text = text;
    box->width = adv * 28.0f + c;
    if (a)
        box->m_24 = b ? (adv * 0.5f + size.x) * 0.01f : 0.0f;
    CVec2 anchor(g_fe_570868, cy);
    CVec2 pivot(0.5f, 0.5f);
    box->pos = anchor - pivot * size;
    box->size = size;
    box->colour = g_fe_5578B0;
    box->draw = DrawHelpBox;
}

// FUNCTION: 0x000cad00
void C_vt_003AB4C0::SetText(const unsigned short *text, bool a, bool b, float width)
{
    g_fe_46889C.list.pos = 0;
    g_fe_46889C.list.count = 1;
    g_fe_46889C.text = text;
    int tex = g_feTextureId;
    Raw<CFeListPos *>(0xc) = &g_fe_46889C.list;
    Raw<CFeHelpText *>(0x10) = &g_fe_46889C;
    Raw<bool>(0x6d) = false;
    Raw<float>(0x50) = width;
    if (m_sprites[0]) {
        g_feTexDict.Free(m_sprites[0], m_layer);
        m_sprites[0] = 0;
    }
    if (text) {
        CFeSpriteDef *spr = g_feTexDict.Alloc(m_layer, tex);
        m_sprites[0] = spr;
        ((CFeHelpBox *)spr)->Setup(Raw<CFeHelpText *>(0x10)->text, a, b, Raw<float>(0x50));
    }
}
