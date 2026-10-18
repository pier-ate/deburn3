// Widget C_vt_003AB510 (g_widgetMgr+0x4AD0) (config/tu_split.csv tu 329, 0xEE710-0xEEFD0,
// .CRT$XCU segment 310: headers H1 H2 H3 H5 H4 H6). Only Release is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/rdataconst.h"            // g_k39BF24
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "core/maths.h"
#include "core/vec4.h"
#include "audio/soundmgr.h"

// FUNCTION: 0x000eeea0
void C_vt_003AB510::Release()
{
    m_active = false;
    if (m_14) {
        g_feTexDict.Free(m_layer, m_14);
        m_14 = 0;
    }
    if (m_18) {
        g_feTexDict.Free(m_layer, m_18);
        m_18 = 0;
    }
    g_feTexDict.Free(m_layer + 1, m_1c);
    g_feTexDict.Free(m_layer, m_20);
    g_feTexDict.Free(m_layer, m_24);
    g_feTexDict.Free(m_layer, m_28);
    m_1c = 0;
    m_20 = 0;
    m_24 = 0;
    m_28 = 0;
    FeFreeRootSprite(m_root1);
    m_root1 = 0;
    FeFreeRootSprite(m_root0);
    m_root0 = 0;
}

extern float g_fe_4088DC;               // 0x004088DC (32.0f)
extern float g_fe_571F40;               // 0x00571F40

// FUNCTION: 0x000eef50 (NONMATCHING instruction order only: original computes size.x*0.5 and 32*t+414 into XMM1/XMM0 before the first store, we load XMM0/XMM1 differently; tried: direct CVec2 temporaries, operator- with named a/half, extra copy h2, hoisted hx/y locals, a-before-half, y-first float local, t*=scale / t reassigned, scalar stores, size*CVec2 pivot, inline Place helper by const& (45); suspect: XMM first-use order tie (R8b/esc51_xmm), some value the game keeps live; best score 23)
// Places the centre sprite: x from g_fe_571F40, y from t.
void C_vt_003AB510::Func_EEF50(float t)
{
    CFeSpriteDef *s = m_1c;
    CVec2 half(s->size.x * 0.5f, s->size.y);
    CVec2 h2 = half;
    CVec2 a(g_fe_571F40, g_fe_4088DC * t + 414.0f);
    s->pos = a - h2;
}

// FUNCTION: 0x000eed30
// Per-frame update (virtual slot 0): fades the camera-target colour in/out with the screen phase.
// Phases 0-1 fade the centre sprite in (alpha 0), phases 2-4 out (alpha t), phase 5 pulses it.
void C_vt_003AB510::Slot0(int arg)
{
    CVec4 cam = *(const CVec4 *)g_feCameraTarget;
    switch (g_feScreenPhase) {
    case 0:
    case 1:
        cam.w = 0.0f;
        Func_EEF50(1.0f - g_fe_557A60);
        break;
    case 2:
    case 3:
    case 4:
    {
        float t = g_fe_557A60;
        cam.w = t;
        Func_EEF50(1.0f - t);
        break;
    }
    case 5:
    {
        CVec4 white;
        white.x = 1.0f;
        white.y = 1.0f;
        white.z = 1.0f;
        float now = g_audioTime;
        float w;
        if (now - *(float *)&m_2c > 2.0f)
            w = Sin((now - (float)(int)now) * g_k39BF24) + 0.5f;
        else
            w = 0.0f;
        white.w = w;
        m_1c->colour = white;
        break;
    }
    }
    m_root0->colour = cam;
}

#include "cg1/fenode.h"
#include "frontend/C_vt_003AB5D8.h"      // CFeSprite::SetImage
#include "core/textbank.h"
#include "frontend/feicons.h"

extern float     g_fe_571F34;           // 0x00571F34 (title text centre x; XCU-initialised)
extern float     g_fe_571F3C;           // 0x00571F3C (centre x of the two-part line)
extern float     g_fe_571EC4;           // 0x00571EC4 (y of the two-part line)
extern float     g_fe_571F2C;           // 0x00571F2C (width the two-part line is centred in)
extern float     g_fe_571F24;           // 0x00571F24 (logo centre x)
extern float     g_fe_571F38;           // 0x00571F38 (logo centre y)
extern CVec4     g_fe_4088D0;           // 0x004088D0 (the inner node's pos and size)
extern CTexture *g_feTitleLogo4645D0;   // 0x004645D0 (the BURNOUT 3 logo texture)
extern CVec2     g_feTitleLogoUV[2];    // 0x00557760 (uv0, uv1)
extern float     g_feClock4AE200;       // 0x004AE200

// FUNCTION: 0x000ee710 ?Func_EE710@C_vt_003AB510@@ (NONMATCHING MVP draft (p564: harness-visible) from the disassembly and the Ghidra pseudo-C; not tried for a match;
// this=EBX, returns true)
// Builds the title screen (the screen at 0x55A0xx, C_vt_003ABF14::Func_8D790): a root node under the front-end root
// (white, alpha 0: Slot0 fades it in) and an inner node at 0x4088D0, then the texts "A Criterion Games Production"
// (#188, 26 high), the EA line (#3395, 21 high), the prompt (#0, 27 high, drawn by Draw2DTextB in layer + 1), the
// two-part line #189 + #190 (23 high, centred together in g_fe_571F2C, 30 to the right) and the logo (455x146).
void C_vt_003AB510::Func_EE710()
{
    m_active = true;
    m_0B = false;
    CGt2dFrame *root = (CGt2dFrame *)g_feTexDict.m_textureId;
    CGt2dFrame *n0 = root->AddChild();
    const CVec4 &white = *(const CVec4 *)g_feCameraTarget;
    n0->colour.x = white.x;
    n0->colour.y = white.y;
    n0->colour.z = white.z;
    n0->colour.w = 0.0f;
    m_root0 = (CFeSpriteDef *)n0;
    CGt2dFrame *n1 = n0->AddChild();
    m_root1 = (CFeSpriteDef *)n1;
    n1->pos.x = g_fe_4088D0.x;
    n1->pos.y = g_fe_4088D0.y;
    n1->size.x = g_fe_4088D0.z;
    n1->size.y = g_fe_4088D0.w;
    g_feTexDict.m_layers[m_layer + 1].m_0C = (int)n1;
    int parent = (int)m_root0;
    m_14 = g_feTexDict.Alloc(parent, m_layer);
    m_18 = g_feTexDict.Alloc(parent, m_layer);
    m_1c = g_feTexDict.Alloc(parent, m_layer + 1);
    m_20 = g_feTexDict.Alloc(parent, m_layer);
    m_24 = g_feTexDict.Alloc(parent, m_layer);
    m_28 = g_feTexDict.Alloc(parent, m_layer);
    const unsigned short *const *str = g_textBank->strings;
    CVec4 c;
    if (m_14) {
        CVec2 a(g_fe_571F34, 26.0f), p(0.5f, 0.0f);
        c.x = c.y = c.z = 0.9f;
        c.w = 1.0f;
        m_14->SetupFontText(g_font, &a, &p, &c, str[0x2F0 / 4], (PFN_FeSpriteDraw)Draw2DTextA, 26.0f);
    }
    if (m_18) {
        CVec2 a(g_fe_571F34, 46.0f), p(0.5f, 0.0f);
        c = *(const CVec4 *)&g_feFade;                 // front-end colour 0 (175, 210, 255)
        m_18->SetupFontText(g_font, &a, &p, &c, str[0x350C / 4], (PFN_FeSpriteDraw)Draw2DTextA, 21.0f);
    }
    {
        CVec2 a(g_fe_571F40, 414.0f), p(0.5f, 1.0f);
        m_1c->SetupFontText(g_font, &a, &p, &white, str[0], (PFN_FeSpriteDraw)Draw2DTextB, 27.0f);
    }
    c.x = c.y = c.z = 0.75f;
    c.w = 1.0f;
    {
        CVec2 a(g_fe_571F3C, g_fe_571EC4), p(0.5f, 0.5f);
        m_20->SetupFontText(g_font, &a, &p, &c, str[0x2F4 / 4], (PFN_FeSpriteDraw)Draw2DTextA, 23.0f);
        m_24->SetupFontText(g_font, &a, &p, &c, str[0x2F8 / 4], (PFN_FeSpriteDraw)Draw2DTextA, 23.0f);
    }
    {
        float w20 = m_20->size.x;
        float x = (g_fe_571F2C - (w20 + m_24->size.x)) * 0.5f + 30.0f;
        CVec2 a(x, g_fe_571EC4), p(0.0f, 0.5f);
        m_20->SetupFontText(g_font, &a, &p, &c, str[0x2F4 / 4], (PFN_FeSpriteDraw)Draw2DTextA, 23.0f);
        CVec2 a2(w20 + x, g_fe_571EC4);
        m_24->SetupFontText(g_font, &a2, &p, &c, str[0x2F8 / 4], (PFN_FeSpriteDraw)Draw2DTextA, 23.0f);
    }
    {
        CVec2 pos(g_fe_571F24, g_fe_571F38), pivot(0.5f, 0.5f), size(455.0f, 146.0f);
        CVec4 one;
        one.x = one.y = one.z = one.w = 1.0f;
        ((CFeSprite *)m_28)->SetImage(&pos, &pivot, &size, &one, g_feTitleLogo4645D0, &g_feTitleLogoUV[0],
                                      &g_feTitleLogoUV[1], 0);
    }
    m_2c = *(int *)&g_feClock4AE200;
}
