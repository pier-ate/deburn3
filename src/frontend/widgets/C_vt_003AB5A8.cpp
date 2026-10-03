// Front-end widget C_vt_003AB5A8 (config/tu_split.csv tu 307, 0xCD780-0xD0150, .CRT$XCU segment
// 292: headers H1 H2 H3 H5 H4 H6 H7). 28 functions; only Release is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/C_vt_003AB5A8.h"
#include "frontend/femisc.h"
#include "core/conv.h"

// FUNCTION: 0x000cdd80
// Slot 1: free the two sprites and flag the music player (0x411C18).
void C_vt_003AB5A8::Release()
{
    m_active = false;
    if (m_48)
        g_feTexDict.Free(m_48, m_layer);
    if (m_4C)
        g_feTexDict.Free(m_4C, m_layer + 1);
    m_48 = 0;
    m_4C = 0;
    g_fe_411C18 = true;
}

// FUNCTION: 0x000cd7d0
int CFeIdPair::Is(int t, int i) const
{
    CONV_STACK(t);
    CONV_STACK(i);
    if (type == t && index == i)
        return 1;
    return 0;
}

// FUNCTION: 0x000cdfc0
void C_vt_003AB5A8::SelectPage2()
{
    Func_CF2E0(g_fePageIds[1].type, g_fePageIds[1].index);
    if (m_page.type != 2 || m_page.index != 1)
        Func_CF0D0(false, g_fePageIds[1].type, g_fePageIds[1].index);
}

// FUNCTION: 0x000ce000
void C_vt_003AB5A8::SelectPage3()
{
    Func_CF2E0(g_fePageIds[2].type, g_fePageIds[2].index);
    if (m_page.type != 3 || m_page.index != 1)
        Func_CF0D0(false, g_fePageIds[2].type, g_fePageIds[2].index);
}

// FUNCTION: 0x000ce040
void C_vt_003AB5A8::SelectPage4()
{
    Func_CF2E0(g_fePageIds[3].type, g_fePageIds[3].index);
    if (m_page.type != 4 || m_page.index != 1)
        Func_CF0D0(false, g_fePageIds[3].type, g_fePageIds[3].index);
}

// FUNCTION: 0x000d0020
// Convert a UTF-8 string to UTF-16 (64 characters at most) and set it as the text.
void C_vt_003AB5A8::SetTextUtf8(const char *text, bool flag)
{
    UTF16 buf[64];
    Utf8ToUnicode(text, buf, 64);
    SetText(buf, flag);
}

// FUNCTION: 0x000d0120
void C_vt_003AB5A8::Func_D0120(int value)
{
    m_3208 = value;
    Func_CED80B(m_19 ^ m_18, m_1A, m_1B);
}
