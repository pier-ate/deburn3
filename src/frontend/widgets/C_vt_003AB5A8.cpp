// Front-end widget C_vt_003AB5A8 (config/tu_split.csv tu 307, 0xCD780-0xD0150, .CRT$XCU segment
// 292: headers H1 H2 H3 H5 H4 H6 H7). 28 functions; only Release is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/C_vt_003AB5A8.h"
#include "frontend/femisc.h"
#include "core/conv.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/fedraw.h"

// 0x1C4A60 (sprite=ESI, caller-pop, an 8-aligned frame): render2d_005, not declared yet.
void FeSpriteFunc_1C4A60(CFeSpriteDef *spr);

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

// FUNCTION: 0x000cddd0 ?Func_CDDD0@C_vt_003AB5A8@@QAEX_NH@Z (NONMATCHING only the hide path on screen phase 5: the game tests a|b from eax/ecx (loaded a first) and copies them to esi/ebx only on the taken path, mine loads b,a straight into ebx/esi; tried: a||b||c, (a|b)||c, lazy c reload, c local)
// Shows (show) or hides the music-player panel; hiding re-selects the page and, on screen phase 5,
// puts the prompt widget (g_widgetMgr+0xD80) back to the hint saved at +0x3210.
void C_vt_003AB5A8::Func_CDDD0(bool show, int arg)
{
    g_fe_411C18 = !show;
    if (show) {
        if (m_active)
            Release();
        Func_CDAD0(arg);
        if (g_feCurrentScreen == &g_screenMgr.m_s3810) {
            Raw<void *>(0x35C) = 0;
            Raw<bool>(0x1FA1) = false;
        } else {
            Raw<void *>(0x35C) = (void *)DrawFeIcon;
            Raw<bool>(0x1FA1) = true;
        }
        FeSpriteFunc_1C4A60(m_4C);
        CFeIdPair pg = g_fePageIds[6];
        m_page = pg;
        Func_CF0D0(true, pg.type, pg.index);
        if (g_widgetMgr.m_w0D80.m_active) {
            Raw<int>(0x3210) = g_widgetMgr.m_w0D80.Raw<int>(0x10);
            Raw<int>(0x3214) = g_widgetMgr.m_w0D80.Raw<int>(0x14);
            Raw<int>(0x3218) = g_widgetMgr.m_w0D80.Raw<int>(0x18);
            if (g_widgetMgr.m_w0D80.m_active) {
                CFeWidget *prompt = &g_widgetMgr.m_w0D80;
                prompt->Release();
            }
            g_widgetMgr.m_w0D80.Func_D4700(0x40000104, 0, 0xF);
        } else {
            Raw<int>(0x3210) = 0;
            Raw<int>(0x3214) = 0;
            Raw<int>(0x3218) = 0;
            g_widgetMgr.m_w0D80.Func_D4700(0x40000104, 0, 0xF);
        }
    } else {
        Func_CF0D0(false, m_page.type, m_page.index);
        if (m_active)
            Release();
        if (g_feScreenPhase == 5) {
            int a = Raw<int>(0x3210);
            int b = Raw<int>(0x3214);
            if ((a | b) != 0 || Raw<int>(0x3218) != 0) {
                int c = Raw<int>(0x3218);
                if (g_widgetMgr.m_w0D80.m_active) {
                    CFeWidget *prompt = &g_widgetMgr.m_w0D80;
                    prompt->Release();
                }
                g_widgetMgr.m_w0D80.Func_D4700(a, b, c);
            } else if (g_widgetMgr.m_w0D80.m_active) {
                g_widgetMgr.m_w0D80.Release();
            }
        }
    }
}

// FUNCTION: 0x000cd780
bool FeVec4Equal(const CVec4 &a, const CVec4 &b)
{
    CVec4 d;
    d.v = _mm_sub_ps(b.v, a.v);
    const CVec4 *pd = &d;
    int one = 1;
    bool differs;
    __asm {
        mov     esi, pd
        xorps   xmm0, xmm0
        cmpneqps xmm0, [esi]
        movmskps eax, xmm0
        cmp     eax, 0
        cmovne  eax, one
        mov     differs, al
    }
    if (!differs)
        return true;
    return false;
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

// FUNCTION: 0x000cdf80
void C_vt_003AB5A8::Func_CDF80()
{
    Func_CF2E0(g_fePageIds[0].type, g_fePageIds[0].index);
    if (m_page.type != 1 || m_page.index != 1)
        Func_CF0D0(false, g_fePageIds[0].type, g_fePageIds[0].index);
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

// FUNCTION: 0x000ce200 ?Func_CE200@C_vt_003AB5A8@@QAEXXZ (NONMATCHING the game keeps the decremented type in edx and decrements a copy in eax again (no fold to 1) and loads the constant 1 after the store; mine folds t-1 to 1 and hoists it; tried: t local, t--/--t, memory-form decrement, <1 vs <=0)
// Step the page back one (skipping page 2 of type 0xB), wrapping to 4.
void C_vt_003AB5A8::Func_CE200()
{
    Func_CF0D0(false, m_page.type, m_page.index);
    m_page.type--;
    if (m_page.type == 2 && m_page.index == 0xb)
        m_page.type--;
    if (m_page.type < 1)
        m_page.type = 4;
    Func_CF0D0(true, m_page.type, m_page.index);
}

// FUNCTION: 0x000ce250 ?Func_CE250@C_vt_003AB5A8@@QAEXXZ (NONMATCHING the game keeps the first-step type in edx and recomputes (edx+1)%5 with idiv (no fold of the second step to 3); mine folds it to the constant; same as Func_CE200; tried: local t, ++/%= form, Is() inline, pointer to type, braces)
// Step the page forward one (skipping page 2 of type 0xB), wrapping to 1.
void C_vt_003AB5A8::Func_CE250()
{
    Func_CF0D0(false, m_page.type, m_page.index);
    m_page.type = (m_page.type + 1) % 5;
    if (m_page.type == 2 && m_page.index == 0xb)
        m_page.type = (m_page.type + 1) % 5;
    if (m_page.type == 0)
        m_page.type = 1;
    Func_CF0D0(true, m_page.type, m_page.index);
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
