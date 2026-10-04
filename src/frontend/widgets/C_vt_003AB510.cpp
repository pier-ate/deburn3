// Widget C_vt_003AB510 (g_widgetMgr+0x4AD0) (config/tu_split.csv tu 329, 0xEE710-0xEEFD0,
// .CRT$XCU segment 310: headers H1 H2 H3 H5 H4 H6). Only Release is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"

// FUNCTION: 0x000eeea0
void C_vt_003AB510::Release()
{
    m_active = false;
    if (m_14) {
        g_feTexDict.Free(m_14, m_layer);
        m_14 = 0;
    }
    if (m_18) {
        g_feTexDict.Free(m_18, m_layer);
        m_18 = 0;
    }
    g_feTexDict.Free(m_1c, m_layer + 1);
    g_feTexDict.Free(m_20, m_layer);
    g_feTexDict.Free(m_24, m_layer);
    g_feTexDict.Free(m_28, m_layer);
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

// FUNCTION: 0x000eef50 (NONMATCHING instruction order only: original computes size.x*0.5 and 32*t+414 into XMM1/XMM0 before the first store, we load XMM0/XMM1 differently; tried: direct CVec2 temporaries, operator- with named a/half, extra copy h2, hoisted hx/y locals, a-before-half)
// Places the centre sprite: x from g_fe_571F40, y from t.
void C_vt_003AB510::Func_EEF50(float t)
{
    CFeSpriteDef *s = m_1c;
    CVec2 half(s->size.x * 0.5f, s->size.y);
    CVec2 h2 = half;
    CVec2 a(g_fe_571F40, g_fe_4088DC * t + 414.0f);
    s->pos = a - h2;
}
