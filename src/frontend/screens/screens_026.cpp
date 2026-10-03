// Front-end screen g_screenMgr.m_s0D28 (C_vt_003ABE3C) and neighbours (config/tu_split.csv tu 235,
// 0x87600-0x89950). Only the small helpers are decompiled so far.
#include "core/conv.h"
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/screens_026.h"
#include "frontend/C_vt_003AC150.h"
#include "frontend/C_vt_003AB500.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/online/screens_C_vt_003ABF84.h"
#include "core/textbank.h"
#include "audio/sfxplayer.h"
#include "gamemodes/modec.h"
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"

// 0x8A730 (this=EAX, player=EDI): the online screens' shared per-frame update (C_vt_003AC084.cpp).
void UpdateOnlineScreen(COnlineScreen3ABF84 *screen, COnlinePlayerInput *player);


// The button-prompt bar of the screen: SetPrompt (0xCBDE0) open-coded.
static __forceinline void SetPromptBar(int textId, int style)
{
    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *text = strings[textId];
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[7].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[7].first]];
    if (g_promptButtons[7].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[7].second]];
    g_widgetMgr.m_w0E70.SetPromptTexts(7, text, button1, button2, style, false);
}

// FUNCTION: 0x000877d0 ScreenSetMask
// (esc5: the dead push ecx/pop ecx is the R7b alignment pad for RefreshButtons, see CONV_ALIGN_NEED there)
void __stdcall ScreenSetMask(C_vt_003ABE3C *screen, unsigned __int64 mask)
{
    CMaskScreenView *s = View(screen);
    s->m_49 = (mask & 0x419E9003) != 0;
    s->m_4a = (mask & 0x000001C00020681Cui64) != 0;
    if (mask != s->m_mask) {
        s->m_mask = mask;
        s->RefreshButtons();
    }
}

// FUNCTION: 0x00087830
void Func_87830()
{
    Func_E9C50(&g_widgetMgr.m_w6620);
    Func_61F20(g_463C78);
    Func_C8A60(g_fe_463D57, &g_widgetMgr.m_w0A98);
}

// FUNCTION: 0x00087860
void CMaskScreenView::RefreshButtons()
{
    CONV_ALIGN_NEED();                  // 0x877D0/0x87600/0x87790 keep esp aligned for this call (R7b)
    unsigned __int64 mask = 0;
    if (g_fe_5A3759) {
        if (g_widgetMgr.m_w0AC4.m_active) {
            mask = 4;
            if (m_06 > 1)
                mask = 0x104;
        } else {
            mask = m_mask;
        }
    } else {
        if (m_49) {
            mask = 0x40000;
            if (!m_4c)
                mask = 1;
        }
        if (g_widgetMgr.m_w0AC4.m_active) {
            mask |= 4;
            if (m_06 > 1)
                mask |= 0x100;
        } else {
            mask |= 0x10;
        }
    }
    CFeWidget *side = &g_widgetMgr.m_w0D80;
    if (g_widgetMgr.m_w0D80.m_active)
        side->Release();
    g_widgetMgr.m_w0D80.Func_D4700((int)mask, (int)(mask >> 32), 3);
}

// FUNCTION: 0x00087ad0
bool CMaskScreenView::Func_87AD0(const unsigned short *list, bool a)
{
    Init(a, list, g_fe_463C88);
    if (g_fe_463D49) {
        Func_E54F0(&g_widgetMgr.m_w6620);
        if (!g_fe_463D4A)
            m_4d = true;
    } else if (g_fe_463D4F || (g_fe_463D4D && g_fe_463D4E && !g_fe_463D51)) {
        Func_E59A0(&g_widgetMgr.m_w6620);
    }
    return true;
}

// FUNCTION: 0x00087b40
bool CMaskScreenView::Func_87B40(const unsigned short *list, bool a)
{
    Init(a, list, g_fe_463C8C);
    Func_E6780(&g_widgetMgr.m_w6620);
    if (!g_widgetMgr.m_w6620.m_active)
        a = false;
    else
        a = g_widgetMgr.m_w6620.m_138 > 0;
    Func_87600(a);
    return true;
}

// FUNCTION: 0x00087ba0
bool CMaskScreenView::Func_87BA0(bool a, const unsigned short *list)
{
    int id = 0xF90;
    if (!g_fe_463D4F) {
        if (g_fe_463D4D) {
            Func_E6B70(&g_widgetMgr.m_w6620);
            id = 0xB1A;
        } else {
            Func_E6780(&g_widgetMgr.m_w6620);
            id = g_fe_463C8C;
        }
    }
    Init(a, list, id);
    if (!g_widgetMgr.m_w6620.m_active)
        a = false;
    else
        a = g_widgetMgr.m_w6620.m_138 > 0;
    Func_87600(a);
    return true;
}

// FUNCTION: 0x00087c30
bool CMaskScreenView::PromptConfirm()
{
    Init(false, 0, g_fe_463C8C);
    m_38 = 2;
    SetPromptBar(0x124, 5);
    return true;
}

// FUNCTION: 0x00087cb0
bool CMaskScreenView::PromptSelect()
{
    Init(false, 0, g_fe_463C8C);
    m_38 = 1;
    SetPromptBar(0x123, 4);
    return true;
}

// FUNCTION: 0x00088720
// Leaves the screen: the session mode (slot 37 = 5) or the game owner flags the players, then the
// fade-out phase starts and the confirm jingle plays once (PlayFeStartSound inlined).
void Func_88720()
{
    CModeIface *mode = *(CModeIface **)((char *)g_session + 0x1B8);
    if (mode->Slot37() == 5 || g_netSession.IsGameOwner())
        MarkPlayersPending2();
    g_fe_557A68 = 0x41;
    g_feFlag_55927F = false;
    g_feScreenTimer = g_fe_557838;
    g_feScreenPhase = 3;
    PlayFeStartSound();
}

// FUNCTION: 0x000892f0
int __cdecl CompareSortRecords(const SSortRecord *a, const SSortRecord *b)
{
    if (!b->m_valid)
        return -1;
    if (!a->m_valid)
        return 1;
    if (b->m_key > a->m_key)
        return -1;
    if (a->m_key > b->m_key)
        return 1;
    return 0;
}

// FUNCTION: 0x00088cc0
// Slot 0 of the online list screens (shared by C_vt_003ABEA4 and C_vt_003ABF04).
void C_vt_003ABEA4::Slot0()
{
    if (g_feScreenPhase == 5)
        UpdateOnlineScreen(reinterpret_cast<COnlineScreen3ABF84 *>(this), &g_onlinePlayers[g_onlineActivePlayer]);
}
