// Online screen C_vt_003AC0F0 (config/tu_split.csv tu 267, 0xAB850-0xADFE0, .CRT$XCU segment 253:
// headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "audio/sfxplayer.h"
#include "frontend/online/screens_C_vt_003AC0F0.h"
#include "frontend/online/screens_online_004.h"     // CloseEntryWidgets
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "net/netsession_min.h"
#include "core/textbank.h"
#include "frontend/online/screens_C_vt_003ABF04.h"     // g_feTextHeap
#include "cg1/unicode.h"
#include "cg1/buddyclient.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/screens_C_vt_003ABE14.h"     // OnlineShowPrompt
#include "frontend/online/screens_C_vt_003ABF34.h"     // OnlineIsController
#include "frontend/online/screens_C_vt_003ABF94.h"     // LobbyPromptCb0
#include "net/fesprites.h"
#include "frontend/feheap.h"
#include "game/raceobj.h"
#include "game/input.h"

// The fields OnlineFriendsActivate fills (COnlineScreen3AC0F0 keeps them as padding).
struct CFriendsScreenView
{
    char     m_pad00[0xcf4];
    UTF16   *m_names[10];               // +0xCF4 the persona names, 0x10 characters each
    UTF16   *m_extra[10];               // +0xD1C
    UTF16   *m_d44;                     // +0xD44 0x10 characters
    UTF16   *m_d48;                     // +0xD48 0x20 characters
};
// FUNCTION: 0x000ab850?OnlineFriendsActivate@@YA_NPAX@Z (NONMATCHING only the count load/store register (game movzx eax,byte + mov [..+0xca6],ax; ours movzx cx,byte + cx) and the g_textBank load registers after CloseWidgets (game ecx/edx/eax, ours edx/eax/ecx); tried: a CFeListPos* local (fixed the mov eax,esi placement, 16->8), int/unsigned int/unsigned short count locals, pos-first order (worse), an int-param forceinline ResetListPos helper (same), a non-constant return in the Func_CD7F0 stand-in (same); esc274: an int-returning count getter (same), &g_textBank escaped (same), g_fe_57C390 unescaped (62); in both spots ours avoids the register the next call pins (EAX for CloseWidgets' this, EAX/ECX for SetText) and the game does not; suspect: register preference, maybe a SetText stand-in convention detail; esc324: a second driver call site like the game's tail jump 0x6EA28 (callsiteaudit: game 2 sites, ours 1) = same 8; the game's own SetText call sites rotate the textbank load registers (edx/eax/ecx, ecx/edx/eax, eax/ecx/edx) by context, so class: regalloc tie; esc576: `& 0xFF`, `(unsigned int)` / `(short)` casts, an int local (all 8: every form gives a 16-bit `movzx cx` where the game has a 32-bit `movzx eax`), a ternary (23), permuter 500 s mix (8); best score 8)
// Makes the friends screen the current one: text buffers for the persona list, the title widgets
// and the first screen state (this=EAX, no stack arguments).
bool OnlineFriendsActivate(void *screen)
{
    COnlineScreen3AC0F0 *self = (COnlineScreen3AC0F0 *)screen;
    CFriendsScreenView *view = (CFriendsScreenView *)screen;
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = screen;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    int n = 0;
    do {
        UTF16 *text = g_feTextHeap;
        g_feTextHeap += 0x10;
        view->m_names[n] = text;
        text = g_feTextHeap;
        g_feTextHeap += 0x10;
        view->m_extra[n] = text;
        n++;
    } while (n < 10);
    UTF16 *text = g_feTextHeap;
    g_feTextHeap += 0x10;
    view->m_d44 = text;
    text = g_feTextHeap;
    g_feTextHeap += 0x20;
    view->m_d48 = text;
    for (int i = 0; i < g_fe_57C390; i++)
        Utf8ToUnicode((const char *)&g_netSession + 0x9970 + (unsigned char)i * 16, view->m_names[i], 0x10);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 3);
    self->Func_ACB90();
    g_widgetMgr.m_w0F40.Func_CD7F0();
    CFeListPos *list = &self->m_nameList;
    list->count = g_fe_57C390;
    list->pos = 0;
    self->m_state = COnlineScreen3AC0F0::STATE_0;
    self->CloseWidgets();
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x2AF]);
    return true;
}

// FUNCTION: 0x000ab9c0 ?Slot0@COnlineScreen3AC0F0@@UAEXXZ
// The per-frame state machine; only runs while the front end is in phase 5.
void COnlineScreen3AC0F0::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    if (m_state == STATE_LEAVE) {
        if (g_widgetMgr.m_w0E70.Poll(0, g_netSession.IsGameOwner() ? false : true) == 0) {
            g_feFlag_55927F = false;
            g_fe_557A68 = 3;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 4;
            PlayFeBackSound();
        }
        return;
    }
    switch (m_state) {
    case STATE_0:
        Func_AC170();
        break;
    case STATE_MENU:
        Func_AC440();
        break;
    case STATE_2:
        PollTab2();
        break;
    case 3:
        Func_ABB90();
        break;
    case STATE_5:
        Func_AC9A0();
        break;
    case STATE_7:
        Func_AC760();
        break;
    case STATE_4:
        PollPrompt4();
        break;
    }
}

// FUNCTION: 0x000abb20 ?PollPrompt4@COnlineScreen3AC0F0@@
// State 4 (a prompt is up): accepting it rebuilds the menu.
void COnlineScreen3AC0F0::PollPrompt4()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        BuildMenu();
        PlayFeStartSound();
    }
}

// The button flags of a player's input record that the page menu reads (shorts; placeholders).
struct COnlineMenuKeys
{
    char  m_pad00[0x10];
    short m_10;                         // +0x10 left
    char  m_pad12[0x1C - 0x12];
    short m_1C;                         // +0x1C right
    char  m_pad1E[0x28 - 0x1E];
    short m_28;                         // +0x28 up
    char  m_pad2A[0x34 - 0x2A];
    short m_34;                         // +0x34 down
    char  m_pad36[0x40 - 0x36];
    short m_40;                         // +0x40 accept
    char  m_pad42[0x58 - 0x42];
    short m_58;                         // +0x58 back
    char  m_pad5A[0xA0 - 0x5A];
    short m_A0;                         // +0xA0 page 1
    char  m_padA2[0xAC - 0xA2];
    short m_AC;                         // +0xAC page 2
    char  m_padAE[0xB8 - 0xAE];
    short m_B8;                         // +0xB8 page 3
};

// FUNCTION: 0x000abb90 ?Func_ABB90@COnlineScreen3AC0F0@@QAEXXZ
// State 3 (the page menu): back returns to the menu (state 1), the d-pad moves the page cursor,
// accept selects, and the page buttons of the active player (or of any pad, page 4) switch pages.
// One if/else-if chain with no returns (esc108): the CE080 and CE140 arms' identical cue tails then
// merge at the CE080 copy, as in the game (early returns put the shared tail after the CE140 arm).
void COnlineScreen3AC0F0::Func_ABB90()
{
    COnlineMenuKeys *in = (COnlineMenuKeys *)&g_onlinePlayers[g_onlineActivePlayer];
    if (in->m_58) {
        g_sfx.Play(g_sfx.m_channelB, 0x87F985B778000000ui64, 0.3f, 1.0f, false, 0.0f);
        if (m_state == STATE_3) {
            m_state = STATE_MENU;
            g_widgetMgr.m_w0F40.Func_CDDD0(false, 1);
        }
    } else if (in->m_10) {
        g_widgetMgr.m_w0F40.Func_CE080();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (in->m_1C) {
        g_widgetMgr.m_w0F40.Func_CE140();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (in->m_28) {
        g_widgetMgr.m_w0F40.Func_CE200();
        g_sfx.PlayKbMove();
    } else if (in->m_34) {
        g_widgetMgr.m_w0F40.Func_CE250();
        g_sfx.PlayKbMove();
    } else if (in->m_40) {
        CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_w0F40;
        w.Func_CF2E0(w.m_page.type, w.m_page.index);
        g_sfx.PlayKbSelect();
    } else if (in->m_A0) {
        g_widgetMgr.m_w0F40.Func_CDF80();
        g_sfx.PlayKbSelect();
    } else if (in->m_AC) {
        g_widgetMgr.m_w0F40.SelectPage2();
        g_sfx.PlayKbSelect();
    } else {
        bool page3 = false;
        if (in)
            page3 = in->m_B8 != 0;
        if (page3) {
            g_widgetMgr.m_w0F40.SelectPage3();
            g_sfx.PlayKbSelect();
        } else {
            CPad *pads[kNumPads];
            g_game.input.GetPads(pads, 0);
            for (char i = 0; i < kNumPads; i++) {
                CPad *p = pads[i];
                bool hit = false;
                if (p)
                    hit = p->menu.rep[15].pressed != 0;
                if (hit) {
                    g_sfx.PlayKbSelect();
                    g_widgetMgr.m_w0F40.SelectPage4();
                    return;
                }
            }
        }
    }
}

// FUNCTION: 0x000abd70 ?CloseWidgets@COnlineScreen3AC0F0@@
// Back to state 0: closes the widgets and shows the persona list again.
void COnlineScreen3AC0F0::CloseWidgets()
{
    m_state = STATE_0;
    if (g_widgetMgr.m_w0AC4.m_active)
        g_widgetMgr.m_w0AC4.Release();
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Release();
    if (g_widgetMgr.m_w4A10.m_active) {
        g_widgetMgr.m_w4A10.m_active = false;
        if (g_widgetMgr.m_w4A10.Raw<void *>(0x14)) {
            g_feTexDict.Free(g_widgetMgr.m_w4A10.m_layer, g_widgetMgr.m_w4A10.Raw<void *>(0x14));
            g_widgetMgr.m_w4A10.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    g_widgetMgr.m_w49D0.Func_ECA20(&g_feTextBoxPos, &g_feTextBoxSize, &g_feTextBoxAlign, m_18);
    g_widgetMgr.m_w49D0.Func_ED6C0();
}

// The online player's navigation flags (g_onlinePlayers[g_onlineActivePlayer], stride 0x188):
// only the ones the persona list reads.
struct COnlineNavView
{
    char  m_pad00[0x28];
    short m_up;                         // +0x28
    char  m_pad2a[0x34 - 0x2a];
    short m_down;                       // +0x34
    char  m_pad36[0x40 - 0x36];
    short m_accept;                     // +0x40
    char  m_pad42[0x58 - 0x42];
    short m_back;                       // +0x58
    char  m_pad5a[0x88 - 0x5a];
    short m_home;                       // +0x88
};

extern float g_fe_56F140;               // 0x0056F140 menu y
extern float g_fe_56F154;               // 0x0056F154 menu width
extern float g_fe_56F1AC;               // 0x0056F1AC menu x
extern CVec2 g_fe_405AB0;               // 0x00405AB0 panel anchor (48, 112)
extern CVec2 g_fe_405AB8;               // 0x00405AB8 panel size (544, 288)
extern CVec2 g_fe_4A3088;               // 0x004A3088 panel pivot

// One buddy-roster flag of the persona (the game inlines the lookup + test at every use).
template <int (*Test)(BuddyRosterT *)>
static __forceinline bool RosterFlag(const char *name)
{
    BuddyRosterT *e = BuddyApiFind(g_buddyClient.m_ref, name);
    if (!e)
        return false;
    return Test(e) == 1;
}

// COnlineScreen3AC0F0::AddItem inlined (the game calls it out of line only for the first entry).
static __forceinline void AddItemInline(COnlineScreen3AC0F0 *s, int value, bool enabled, int textId)
{
    CMenuItem *item = &s->m_items[s->m_numItems];
    item->text = g_textBank->strings[textId];
    item->enabled = enabled;
    item->highlight = false;
    s->m_values[s->m_numItems] = value;
    s->m_numItems++;
}

// FUNCTION: 0x000abe10 ?BuildMenu@COnlineScreen3AC0F0@@ (NONMATCHING prologue, widget closes, the four roster flags, the AddItem/inline sites 0-1 and the branch layout match (one shared copy of the blocked item); left: item 2 (game loads m_connected into CL once and reuses its cmp for `enabled = !connected` after the text store; ours folds it to a constant false or re-reads memory) and the g_textBank load register order in the inline sites; tried: separate item-1 copies, shared copy, !connected re-read, online local; esc345: an `offline = !online` local before the test (folded, 73), `offline = !m_connected` before a test that reads the global again (134))
// Closes the widgets and builds the persona menu from what the buddy list reports (pending, invited,
// blocked, flagged), then lays it out with the vertical menu widget and a backing panel.
void COnlineScreen3AC0F0::BuildMenu()
{
    m_state = STATE_MENU;
    if (g_widgetMgr.m_w0AC4.m_active)
        g_widgetMgr.m_w0AC4.Release();
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Func_ED140();
    if (g_widgetMgr.m_w4A10.m_active) {
        g_widgetMgr.m_w4A10.m_active = false;
        if (g_widgetMgr.m_w4A10.Raw<void *>(0x14)) {
            g_feTexDict.Free(g_widgetMgr.m_w4A10.m_layer, g_widgetMgr.m_w4A10.Raw<void *>(0x14));
            g_widgetMgr.m_w4A10.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    bool pending = RosterFlag<BuddyRosterIsPending>(m_name);
    bool flagged = RosterFlag<BuddyRosterFlag>(m_name);
    bool invited = RosterFlag<BuddyRosterIsInvited>(m_name);
    bool blocked = RosterFlag<BuddyRosterIsBlocked>(m_name);
    m_numItems = 0;
    if (!invited && !blocked) {
        if (!pending && g_buddyClient.m_connected)
            AddItem(0, false, 0x4e);
    } else if (blocked && g_buddyClient.m_connected) {
        AddItemInline(this, 1, false, 0x25);
    }
    bool online = g_buddyClient.m_connected;
    if (online && pending)
        AddItemInline(this, 2, !online, 0x1c);
    AddItemInline(this, 3, false, 0x4f);
    if (!flagged && g_buddyClient.m_connected)
        AddItemInline(this, 4, false, 0x1f);
    AddItemInline(this, 5, false, 0x42b);
    m_menuList.pos = 0;
    m_menuList.count = m_numItems;
    g_widgetMgr.m_w0AC4.Setup(g_fe_56F1AC, g_fe_56F140, 26.0f, 34.0f, &m_menuList, m_items, true,
                              g_fe_56F154, false);
    CFeSpriteSetup *&panel = g_widgetMgr.m_w0AC4.Raw<CFeSpriteSetup *>(0x60);
    if (!panel)
        panel = (CFeSpriteSetup *)g_feTexDict.Alloc(g_widgetMgr.m_w0AC4.Raw<int>(0xa8), g_widgetMgr.m_w0AC4.m_layer);
    panel->SetupPanelEx(&g_fe_405AB0, &g_fe_4A3088, &g_fe_405AB8, 0x1f, 0);
}

// FUNCTION: 0x000ac170 ?Func_AC170@COnlineScreen3AC0F0@@
// State 0: the persona list. Up/down move the cursor (CSfxPlayer's vertical cue is expanded at
// both sites), accept copies the persona's name and builds the menu, back/home leave the screen.
void COnlineScreen3AC0F0::Func_AC170()
{
    COnlineNavView *nav = (COnlineNavView *)&g_onlinePlayers[g_onlineActivePlayer];
    C_vt_003AB590 &bar = g_widgetMgr.m_w4A10;
    if (!bar.m_active) {
        bar.m_active = true;
        bar.m_0B = false;
        bar.Raw<CFeListPos *>(0x0C) = &m_nameList;
        bar.Raw<int>(0x18) = -1;
        bar.Raw<int>(0x1C) = 1;
        bar.Raw<void *>(0x10) = g_widgetMgr.m_w49D0.m_0c;
    }
    bool kicked = g_buddyClient.m_kicked;
    g_buddyClient.m_kicked = false;
    if (kicked)
        Func_ACB90();
    if (nav->m_up && m_nameList.pos) {
        m_nameList.pos--;
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
        }
    }
    if (nav->m_down && m_nameList.pos + 1 < m_nameList.count) {
        m_nameList.pos++;
        if (!g_sfx.m_verticalStarted) {
            g_sfx.m_verticalStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
        }
    } else if (nav->m_accept) {
        PlayFeStartSound();
        strncpy(m_name, (const char *)&g_netSession + 0x9970 + (unsigned char)m_nameList.pos * 16, 0x10);
        BuildMenu();
    }
    if (nav->m_back)
        OnlineScreenBack(3);
    else if (nav->m_home) {
        g_fe_557A68 = 0x24;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000ac440 ?Func_AC440@COnlineScreen3AC0F0@@
// State 1: the persona's menu. Up/down move the cursor; accept runs the entry's action (block /
// text / report prompts, or leaves with a result code); back returns to the persona list.
void COnlineScreen3AC0F0::Func_AC440()
{
    COnlineNavView *nav = (COnlineNavView *)&g_onlinePlayers[g_onlineActivePlayer];
    if (!m_name[0]) {
        CloseWidgets();
        return;
    }
    if (nav->m_up && m_menuList.pos) {
        m_menuList.pos--;
        return;
    }
    if (nav->m_down && m_menuList.pos + 1 < m_menuList.count) {
        m_menuList.pos++;
        return;
    }
    if (nav->m_accept && !m_items[m_menuList.pos].enabled) {
        g_sfx.Func_141440();
        switch (m_values[m_menuList.pos]) {
        case 0:
            m_state = STATE_2;
            if (g_buddyClient.Block(m_name, (BuddyDoneT)PromptCallbackA, this) == 0)
                FeSetPrompt(0, g_textBank->strings[0x51], 0xF, false);
            else
                FeSetPrompt(2, g_textBank->strings[0x53], 0, false);
            return;
        case 1:
            m_state = STATE_7;
            FeSetPrompt(7, g_textBank->strings[0x43], 5, false);
            return;
        case 2:
            m_state = STATE_3;
            g_widgetMgr.m_w0F40.Func_CDDD0(true, 1);
            g_widgetMgr.m_w0F40.Func_D0120(0x27E);
            return;
        case 3:
            g_fe_557A68 = 0x2C;
            break;
        case 4:
            m_state = STATE_5;
            FeSetPrompt(7, g_textBank->strings[0x47], 5, false);
            return;
        case 5:
            g_fe_557A68 = 0x2A;
            break;
        default:
            return;
        }
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
    } else if (nav->m_back) {
        CloseWidgets();
    } else if (nav->m_home) {
        g_fe_557A68 = 0x24;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000ac720 ?PollTab2@COnlineScreen3AC0F0@@
void COnlineScreen3AC0F0::PollTab2()
{
    if (PromptState() == 2) {
        if (g_game.input.MenuAccept(0)) {
            BuildMenu();
            g_sfx.Func_141440();
        }
    }
}

// FUNCTION: 0x000adf90 ?AddItem@COnlineScreen3AC0F0@@
// Appends an entry (this EAX, textId ESI, value and enabled flag on the stack).
void COnlineScreen3AC0F0::AddItem(int value, bool enabled, int textId)
{
    CMenuItem *item = &m_items[m_numItems];
    item->text = g_textBank->strings[textId];
    item->enabled = enabled;
    item->highlight = false;
    m_values[m_numItems] = value;
    m_numItems++;
}

// FUNCTION: 0x000adf10 ?PromptCallbackA@@YAXDPAX@Z
// Completion callback of a lobby request (cdecl, passed by address): shows its result as a prompt.
// One FeSetPrompt per branch: the inlined copies are tail-merged (esc8).
void PromptCallbackA(char flag, void *user)
{
    if (flag) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x52], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x53], 0, false);
    }
}

// FUNCTION: 0x000ac920 ?PromptCallbackB@@YAXDPAX@Z
void PromptCallbackB(char flag, void *user)
{
    if (flag) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x45], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x46], 0, false);
    }
}

// FUNCTION: 0x000add60 ?Func_ADD60@COnlineScreen3AC0F0@@
// State 3 resume with the entered text: sends it to the buddy being looked at and waits on the
// result prompt (state 4); an empty text rebuilds the menu.
void COnlineScreen3AC0F0::Func_ADD60()
{
    if (m_state == STATE_3) {
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 1);
        const UTF16 *name = g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4);
        if (WStrLen(name) > 0) {
            char text[200];
            UnicodeToUtf8(name, text, 200);
            m_state = STATE_4;
            g_buddyClient.m_110Done = OnlineShowPrompt;
            g_buddyClient.m_110User = this;
            int error = BuddyTranslateError(BuddyApiSendText(g_buddyClient.m_ref, m_name, text,
                                                             BuddyErrorCallback, &g_buddyClient));
            if (error == 0) {
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(0, g_textBank->strings[0x2C], 0xF, false);
            } else {
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(2, g_textBank->strings[0xBA], 0, false);
            }
        } else {
            BuildMenu();
        }
    }
}

// FUNCTION: 0x000adee0 ?ResumeFromState3@COnlineScreen3AC0F0@@
// State 3 goes back to the menu and shows the g_widgetMgr+0xF40 widget.
void COnlineScreen3AC0F0::ResumeFromState3()
{
    if (m_state == STATE_3) {
        m_state = STATE_MENU;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 1);
    }
}

// FUNCTION: 0x000ac760 ?Func_AC760@COnlineScreen3AC0F0@@
// Both prompts are written again inside the blocked arm with their own return (as 0x94860); the
// outer failure prompt then becomes the game's `mov ecx; jmp` stub.
// State 7 (a lobby prompt is up): accepting it tries to block the buddy, back/other keys return to
// the menu. The start-cue helper of CSfxPlayer is expanded here (0x141440's body).
void COnlineScreen3AC0F0::Func_AC760()
{
    int result = g_widgetMgr.m_w0E70.Poll(0, true);
    if (result == 4) {
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        int error = 1;
        bool blocked = false;
        if (entry) {
            blocked = BuddyRosterIsBlocked(entry) == 1;
            if (blocked) {
                g_buddyClient.m_blockDone = (BuddyDoneT)PromptCallbackB;
                g_buddyClient.m_blockUser = this;
                error = BuddyTranslateError(
                    BuddyApiBlockEx(g_buddyClient.m_ref, m_name, 2, BuddyBlockCallback, &g_buddyClient));
                if (error == 0 && blocked) {
                    g_widgetMgr.m_w0E70.Func_CCC90();
                    const unsigned short *const *strings = g_textBank->strings;
                    const unsigned short *text = strings[0x44];
                    const unsigned short *button1 = 0;
                    const unsigned short *button2 = 0;
                    if (g_promptButtons[0].first <= 9)
                        button1 = strings[g_buttonTextIds[g_promptButtons[0].first]];
                    if (g_promptButtons[0].second <= 9)
                        button2 = strings[g_buttonTextIds[g_promptButtons[0].second]];
                    g_widgetMgr.m_w0E70.SetPromptTexts(0, text, button1, button2, 0xF, false);
                    return;
                }
                g_widgetMgr.m_w0E70.Func_CCC90();
                const unsigned short *const *strings = g_textBank->strings;
                const unsigned short *text = strings[0x46];
                const unsigned short *button1 = 0;
                const unsigned short *button2 = 0;
                if (g_promptButtons[2].first <= 9)
                    button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
                if (g_promptButtons[2].second <= 9)
                    button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
                g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
                return;
            }
        }
        g_widgetMgr.m_w0E70.Func_CCC90();
        const unsigned short *const *strings = g_textBank->strings;
        const unsigned short *text = strings[0x46];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[2].first <= 9)
            button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
        if (g_promptButtons[2].second <= 9)
            button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
        g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
    } else {
        if (result == 5)
            g_sfx.Func_141480();
        else if (result == 0)
            g_sfx.Func_141440();
        else
            return;
        m_state = STATE_MENU;
        BuildMenu();
    }
}

// FUNCTION: 0x000ac9a0 ?Func_AC9A0@COnlineScreen3AC0F0@@
// State 5 (a request prompt is up): accepting it sends the request for the persona (the result
// prompt is shown by the buddy callback), back/other keys return to the menu. The start-cue helper
// of CSfxPlayer is expanded in the accept arm.
void COnlineScreen3AC0F0::Func_AC9A0()
{
    int result = g_widgetMgr.m_w0E70.Poll(0, !OnlineIsController());
    if (result == 4) {
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        g_buddyClient.m_F0Done = (BuddyDoneT)LobbyPromptCb0;
        g_buddyClient.m_F0User = this;
        int error = BuddyTranslateError(
            BuddyApiNamedRequest(g_buddyClient.m_ref, m_name, BuddyF0Callback, &g_buddyClient));
        if (error == 0) {
            BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
            if (entry)
                BuddyRosterSetMark(entry, error);
            g_widgetMgr.m_w0E70.Func_CCC90();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[0x48];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[0].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[0].first]];
            if (g_promptButtons[0].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[0].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(0, text, button1, button2, 0xF, false);
        } else {
            g_widgetMgr.m_w0E70.Func_CCC90();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[0x4A];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[2].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
            if (g_promptButtons[2].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
        }
    } else if (result == 0) {
        g_sfx.Func_141440();
        BuildMenu();
    } else if (result == 5) {
        BuildMenu();
        g_sfx.Func_141480();
    }
}

// The cell callbacks DrawFeCellFitB (0x001C3750) and FeDrawCellText (0x001C4750): cg1/fenode.h.
extern "C" int BuddyRosterHasMessage(BuddyRosterT *entry);     // 0x211460 (placeholder name; non-LTCG, caller-pop)
extern int g_fe_464618;                 // 0x00464618 (= g_carSlots+0x600; TODO(merge): a member of g_carSlots)
extern int g_46469C;                    // 0x0046469C (hud/awardswidget.h)
struct CFont;
extern CFont *g_fontSmall;              // 0x004D6188 (frontend/online/screens_C_vt_003AC094.h)
extern char g_fe_57C2F0[];              // 0x0057C2F0 the friends' names, 16 bytes each (g_buddyClient+0x124)

// One axis entry of the table (a row or a column): the two extents and a flag (0xC bytes).
struct SOnlineAxis3AC0F0
{
    float a, b;
    bool  flag;
};
static __forceinline void SetAxis(SOnlineAxis3AC0F0 &e, float a, float b)
{
    e.a = a;
    e.b = b;
    e.flag = false;
}
// One cell: the two draw callbacks and their context (0xC bytes; a row is four of them).
struct SOnlineCell3AC0F0
{
    void (*draw)();
    void (*drawText)();
    void *data;
};

// FUNCTION: 0x000acb90 ?Func_ACB90@COnlineScreen3AC0F0@@QAEXXZ (NONMATCHING store order and register use: the game loads the constants (24, 1, 21, 7, 10, 464) into xmm0-xmm6 up front, writes the row/column extents and every label/icon in one interleaved run and keeps this in ESI with EBX/EDI saved after the first stores; ours schedules them in source order with a different frame (0x28 vs 0x38) and rolls the label/icon loop; tried: rolled vs unrolled row extents, title position written twice)
// Lays the 11 x 4 table out: the row and column extents, the title and caption labels, ten rows of
// two labels and an icon, the arrow icon, and the 11 x 4 grid of cell callbacks (row 0 is the header;
// rows 1.. show the friend's icons when the buddy library knows the name).
// Offsets are TODO(merge): the table's records are padding (m_18) in the header.
void COnlineScreen3AC0F0::Func_ACB90()
{
    RawAt<CVec2>(this, 0x18) = CVec2(-1.0f, -1.0f);
    RawAt<int>(this, 0x20) = 11;
    RawAt<int>(this, 0x24) = 4;
    SOnlineAxis3AC0F0 *rows = &RawAt<SOnlineAxis3AC0F0>(this, 0x38);
    SOnlineAxis3AC0F0 *cols = &RawAt<SOnlineAxis3AC0F0>(this, 0xBC);
    SOnlineCell3AC0F0 *cells = &RawAt<SOnlineCell3AC0F0>(this, 0xEC);
    RawAt<SOnlineAxis3AC0F0 *>(this, 0x28) = rows;
    RawAt<SOnlineAxis3AC0F0 *>(this, 0x2C) = cols;
    RawAt<SOnlineCell3AC0F0 *>(this, 0x30) = cells;
    RawAt<int>(this, 0x34) = RawAt<int>(this, 0xD44);
    rows[0].a = 0.0f;
    rows[0].b = 24.0f;
    rows[0].flag = false;
    SetAxis(rows[1], 1.0f, 24.0f);
    SetAxis(rows[2], 1.0f, 24.0f);
    SetAxis(rows[3], 1.0f, 24.0f);
    SetAxis(rows[4], 1.0f, 24.0f);
    SetAxis(rows[5], 1.0f, 24.0f);
    SetAxis(rows[6], 1.0f, 24.0f);
    SetAxis(rows[7], 1.0f, 24.0f);
    SetAxis(rows[8], 1.0f, 24.0f);
    SetAxis(rows[9], 1.0f, 24.0f);
    SetAxis(rows[10], 1.0f, 24.0f);
    cols[0].a = 7.0f;
    cols[0].b = 24.0f;
    cols[0].flag = false;
    cols[1].a = 10.0f;
    cols[1].b = 21.0f;
    cols[1].flag = false;
    cols[2].a = 10.0f;
    cols[2].b = 464.0f;
    cols[2].flag = false;
    cols[3].a = 0.0f;
    cols[3].b = 0.0f;
    cols[3].flag = false;

    // The title and the caption.
    RawAt<CVec4>(this, 0x640) = g_feFade.colour;
    RawAt<CVec2>(this, 0x650) = CVec2(0.0f, 0.0f);
    RawAt<float>(this, 0x660) = 24.0f;
    RawAt<CFont *>(this, 0x664) = g_fontSmall;
    RawAt<int>(this, 0x66C) = 0;
    RawAt<const unsigned short *>(this, 0x668) = g_textBank->strings[0x394];
    RawAt<CVec2>(this, 0x650) = CVec2(0.0f, 0.0f);
    RawAt<CVec4>(this, 0x9B0) = g_feFade.colour;
    RawAt<float>(this, 0x9D0) = 24.0f;
    RawAt<CVec2>(this, 0x9C0) = CVec2(0.0f, 0.0f);
    RawAt<CFont *>(this, 0x9D4) = g_fontSmall;
    RawAt<int>(this, 0x9DC) = 0;
    RawAt<const unsigned short *>(this, 0x9D8) = g_textBank->strings[0x2FBC / 4];
    RawAt<CVec2>(this, 0x9C0) = CVec2(1.0f, 0.0f);

    // Ten rows: two labels and an icon each.
    for (int i = 0; i < 10; i++) {
        RawAt<CVec4>(this, 0x320 + 0x50 * i) = g_feFade.colour;
        RawAt<float>(this, 0x340 + 0x50 * i) = 24.0f;
        RawAt<CFont *>(this, 0x344 + 0x50 * i) = g_fontSmall;
        RawAt<int>(this, 0x348 + 0x50 * i) = RawAt<int>(this, 0xCF4 + 4 * i);
        RawAt<int>(this, 0x34C + 0x50 * i) = 0;
        RawAt<CVec2>(this, 0x330 + 0x50 * i) = CVec2(0.0f, 0.0f);
        RawAt<CVec4>(this, 0x690 + 0x50 * i) = g_feFade.colour;
        RawAt<float>(this, 0x6B0 + 0x50 * i) = 24.0f;
        RawAt<CFont *>(this, 0x6B4 + 0x50 * i) = g_fontSmall;
        RawAt<int>(this, 0x6B8 + 0x50 * i) = RawAt<int>(this, 0xD1C + 4 * i);
        RawAt<CVec2>(this, 0x6A0 + 0x50 * i) = CVec2(1.0f, 0.0f);
        RawAt<int>(this, 0x6BC + 0x50 * i) = 0;
        RawAt<CVec2>(this, 0x9F0 + 0x40 * i) = CVec2(20.0f, 22.0f);
        RawAt<CVec4>(this, 0x9E0 + 0x40 * i) = g_feFade.colour;
        RawAt<int>(this, 0xA10 + 0x40 * i) = g_fe_464618;
        RawAt<CFeUVRect>(this, 0xA00 + 0x40 * i) = g_feIconUVs[0];
        RawAt<CVec2>(this, 0x9F8 + 0x40 * i) = CVec2(0.5f, 0.5f);
    }
    // The arrow icon.
    RawAt<CVec2>(this, 0xC70) = CVec2(21.0f, 14.0f);
    RawAt<CVec4>(this, 0xC60) = g_feFade.colour;
    RawAt<int>(this, 0xC90) = g_46469C;
    RawAt<CFeUVRect>(this, 0xC80) = g_feIconUVs[4];
    RawAt<CVec2>(this, 0xC78) = CVec2(0.5f, 0.5f);

    // The grid of cell callbacks.
    for (int row = 0; row < 11; row++) {
        for (int col = 0; col < 4; col++) {
            SOnlineCell3AC0F0 &cell = cells[row * 4 + col];
            if (row == 0) {
                if (col == 2) {
                    cell.draw = (void (*)())DrawFeCellFitB;
                    cell.drawText = (void (*)())FeDrawCellText;
                    cell.data = &RawAt<char>(this, 0x620);
                } else if (col == 0) {
                    cell.draw = 0;
                    cell.drawText = 0;
                } else if (col == 1) {
                    cell.draw = 0;
                    cell.drawText = 0;
                } else if (col == 3) {
                    cell.draw = 0;
                    cell.drawText = 0;
                    cell.data = &RawAt<char>(this, 0x990);
                }
                continue;
            }
            BuddyRosterT *entry = 0;
            if (g_buddyClient.m_connected && row - 1 < g_fe_57C390)
                entry = BuddyApiFind(g_buddyClient.m_ref, g_fe_57C2F0 + (unsigned char)(row - 1) * 16);
            if (col == 0) {
                bool show = entry && BuddyRosterIsBlocked(entry) == 1;
                cell.draw = show ? (void (*)())DrawFeIcon : 0;
                cell.drawText = show ? (void (*)())FeDrawIconTextAt : 0;
                cell.data = &RawAt<char>(this, 0x9A0 + 0x40 * row);
            } else if (col == 1) {
                bool show = entry && BuddyRosterHasMessage(entry) != 0;
                cell.draw = show ? (void (*)())DrawFeIcon : 0;
                cell.drawText = show ? (void (*)())FeDrawIconTextAt : 0;
                cell.data = &RawAt<char>(this, 0xC60);
            } else if (col == 2) {
                cell.draw = (void (*)())DrawFeCellFitB;
                cell.drawText = (void (*)())FeDrawCellText;
                cell.data = &RawAt<char>(this, 0x2B0 + 0x50 * row);
            } else if (col == 3) {
                cell.draw = 0;
                cell.drawText = 0;
                cell.data = &RawAt<char>(this, 0x620 + 0x50 * row);
            }
        }
    }
}
