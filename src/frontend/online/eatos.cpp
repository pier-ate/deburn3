// EA account terms and date-of-birth screens (config/tu_split.csv tu 245, 0x8DC60-0x90FC0,
// .CRT$XCU segment 234: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include <string.h>
#include <stdio.h>
#include <stddef.h>
#include "frontend/online/screens_eatos.h"
#include "frontend/C_vt_003AB498.h"
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/menuoption.h"
#include "frontend/widgetmgr.h"
#include "net/netsession_min.h"
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "frontend/C_vt_003AB4C8.h"
#include "frontend/menudesc.h"
#include "frontend/menuflow.h"
#include "core/conv.h"
#include "frontend/fescreen.h"
#include "frontend/felist.h"
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "frontend/C_vt_003AB5A8.h"

// FUNCTION: 0x0008dc60 ?Init@SEaEntry@@
void SEaEntry::Init(int textId, char flag, int v)
{
    text = g_textBank->strings[textId];
    m_08 = 0;
    m_0e = flag;
    m_0c = 0;
    kind = 6;
    value = v;
    m_04 = 0;
}

extern float g_fe_572104[];                     // 0x00572104 the scale per item type
extern unsigned short *g_feTextHeap;            // 0x00559278

// Layout of the second terms screen (COnlineScreen3AC02C) as 0x8DCA0 fills it.
struct SEaFormView
{
    char           m_00[4];
    char           confirm[0x20];       // +0x04
    SMenuBody      body[7];             // +0x24 the menu bodies handed to CB3VOptionsSelectComponent::Func_EF170
    unsigned short *text[4];            // +0xB0 name, password, confirmation, e-mail (UTF-16)
    unsigned short count;               // +0xC0 (header)
    unsigned short columns;             // +0xC2
    SEaAccount     *account;            // +0xC4
    char           state;               // +0xC8
    bool           flag;                // +0xC9
};

static __forceinline void FillBody(SMenuBody *b, const unsigned short *title, void *items, unsigned char style, unsigned char kind, unsigned char m0e)
{
    b->title = title;
    b->items = items;
    b->style = style;
    b->kind = kind;
    b->m_0e = m0e;
    b->m_10 = 0;
    b->m_04 = 0;
}

// FillBody without the link field (m_04), which the caller sets afterwards.
static __forceinline void FillBodyHead(SMenuBody *b, const unsigned short *title, void *items, unsigned char style, unsigned char kind, unsigned char m0e)
{
    b->title = title;
    b->items = items;
    b->style = style;
    b->kind = kind;
    b->m_0e = m0e;
    b->m_10 = 0;
}

// FUNCTION: 0x0008dca0
// Makes the second terms (account form) screen current: text buffers for the name, the masked password
// and confirmation and the e-mail, then the form's menu.
bool __stdcall EaFormShow(COnlineScreen3AC02C *screen, bool flag)
{
    SEaFormView *s = (SEaFormView *)screen;
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = s;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    s->flag = flag;
    {
        unsigned short *t = g_feTextHeap;
        g_feTextHeap += 0x20;
        s->text[0] = t;
        *t = 0;
    }
    {
        unsigned short *t = g_feTextHeap;
        g_feTextHeap += 0x20;
        s->text[1] = t;
        *t = 0;
    }
    {
        unsigned short *t = g_feTextHeap;
        g_feTextHeap += 0x20;
        s->text[2] = t;
        *t = 0;
    }
    {
        unsigned short *t = g_feTextHeap;
        g_feTextHeap += 0x40;
        s->text[3] = t;
        *t = 0;
    }
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x101, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    s->account = (SEaAccount *)((char *)&g_menuFlow + 0x848);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x3CD]);
    s->confirm[0] = 0;
    Utf8ToUnicode(s->account->name, s->text[0], 0x20);
    unsigned i;
    for (i = 0; i < strlen(s->account->password); i++)
        s->text[1][i] = '*';
    s->text[1][i] = 0;
    for (i = 0; i < strlen(s->confirm); i++)
        s->text[2][i] = '*';
    s->text[2][i] = 0;
    Utf8ToUnicode(s->account->email, s->text[3], 0x40);
    SMenuHeader *header = (SMenuHeader *)&s->count;
    header->count = 0;
    header->columns = 7;
    FillBody(&s->body[0], g_textBank->strings[0x3CE], s->text[0], 1, 2, 0);
    FillBody(&s->body[1], g_textBank->strings[0x3CF], s->text[1], 1, 2, 0);
    FillBody(&s->body[2], g_textBank->strings[0x3D0], s->text[2], 1, 2, 0);
    FillBody(&s->body[3], g_textBank->strings[0x3D1], s->text[3], 1, 2, 0);
    FillBody(&s->body[4], g_textBank->strings[0x3D2], 0, 0, 6, 0);
    FillBody(&s->body[5], g_textBank->strings[0x3D3], 0, 0, 6, 0);
    FillBodyHead(&s->body[6], s->flag ? g_textBank->strings[0x3F9] : g_textBank->strings[0x11E], 0, 0, 0, 1);
    s->body[6].m_04 = 0;
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, s->body);
    {
        int on = 0;
        if (g_widgetMgr.m_w0B9C.Items()[4].type == 6) {
            if (((char *)s->account)[0xD2] == 0)
                on = 1;
            g_widgetMgr.m_w0B9C.SetItem(4, on, g_fe_572104[6]);
        }
    }
    {
        int on = 0;
        if (g_widgetMgr.m_w0B9C.Items()[5].type == 6) {
            if (((char *)s->account)[0xD3] == 0)
                on = 1;
            g_widgetMgr.m_w0B9C.SetItem(5, on, g_fe_572104[6]);
        }
    }
    g_widgetMgr.m_w0B9C.SetItemEnabled(6, screen->IsFormValid());   // CheckForm, expanded here
    s->state = 0;
    g_widgetMgr.m_w0F40.Func_CD7F0();
    return true;
}


// FUNCTION: 0x0008e0c0 ?Slot0@COnlineScreen3AC02C@@UAEXXZ
// (esc67: matches once Func_D5DA0 takes the mask as one unsigned __int64 (`*d | 4` loads lo then hi). The harness
// needs config/function_starts_vtable_agent.csv without the false start 0x8E800 or its window stops at the jump table.)
// Per-frame update in phase 5 for the account form. State 0: the form's list (up/down move, left/right
// edit the entry under the cursor, accept on the last entry leaves, back goes back); 1: the keyboard
// (as the lobby name screen's); 2: the error prompt; 3: waits for the account request. this = EBP.
void COnlineScreen3AC02C::Slot0()
{
    CONV_ALIGN_NEED();                  // the original realigns (`and esp,-8`) with no local of its own
    SEaFormView *s = (SEaFormView *)this;
    if (g_feScreenPhase != 5)
        return;
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_w0F40;
    switch ((unsigned char)s->state) {
    case 2:
        if (g_widgetMgr.m_w0E70.Poll(0, true) != 0)
            return;
        g_widgetMgr.m_w0E70.Func_CCC90();
        s->state = 0;
        return;
    case 0:
        if (g_game.input.MenuUp(0) && ((CFeListPos *)&s->count)->Prev()
            || g_game.input.MenuDown(0) && ((CFeListPos *)&s->count)->Next()) {
            g_sfx.Func_141400();
            if (s->count == 6 && ((char *)s)[0xAA] == 0) {
                unsigned __int64 *d = (unsigned __int64 *)((char *)&g_widgetMgr.m_w0D80 + 0x10);
                g_widgetMgr.m_w0D80.Func_D5DA0(*d | 4, 3);
            } else {
                unsigned __int64 *d = (unsigned __int64 *)((char *)&g_widgetMgr.m_w0D80 + 0x10);
                g_widgetMgr.m_w0D80.Func_D5DA0(*d & ~4ULL, 3);
            }
            return;
        }
        if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0)) {
            switch (s->count) {
            case 0:
                if (s->flag)
                    return;
                s->state = 1;
                if (g_widgetMgr.m_w0AC4.m_active)
                    g_widgetMgr.m_w0AC4.Release();
                w.Func_CDDD0(true, 0);
                w.Func_D0120(0x280);
                w.SetTextUtf8(s->account->name, false);
                *(int *)&w.m_320C[0] = 0x11;
                return;
            case 1:
                s->state = 1;
                if (g_widgetMgr.m_w0AC4.m_active)
                    g_widgetMgr.m_w0AC4.Release();
                w.Func_CDDD0(true, 0);
                w.Func_D0120(0xC43);
                g_widgetMgr.m_w0F40.Raw<bool>(0x1C) = true;
                w.SetTextUtf8(s->account->password, false);
                *(int *)&w.m_320C[0] = 0x11;
                return;
            case 2:
                s->state = 1;
                if (g_widgetMgr.m_w0AC4.m_active)
                    g_widgetMgr.m_w0AC4.Release();
                w.Func_CDDD0(true, 0);
                w.Func_D0120(0xC43);
                g_widgetMgr.m_w0F40.Raw<bool>(0x1C) = true;
                w.SetTextUtf8(s->confirm, false);
                *(int *)&w.m_320C[0] = 0x11;
                return;
            case 3:
                s->state = 1;
                if (g_widgetMgr.m_w0AC4.m_active)
                    g_widgetMgr.m_w0AC4.Release();
                w.Func_CDDD0(true, 0);
                w.Func_D0120(0x281);
                w.SetTextUtf8(s->account->email, false);
                return;
            case 4:
                ((bool *)s->account)[0xD2] = ((bool *)s->account)[0xD2] == 0;
                g_widgetMgr.m_w0B9C.SetSeparatorOn(4, ((bool *)s->account)[0xD2]);
                return;
            case 5:
                ((bool *)s->account)[0xD3] = ((bool *)s->account)[0xD3] == 0;
                g_widgetMgr.m_w0B9C.SetSeparatorOn(5, ((bool *)s->account)[0xD3]);
                return;
            }
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            g_sfx.Func_141440();
            if (s->count != 6)
                return;
            if (((char *)s)[0xAA] != 0)
                return;
            g_fe_557A68 = 1;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            g_fe_557A6C = g_game.input.m_b38;
            if (!g_sfx.m_started) {
                g_sfx.m_started = true;
                if (g_sfx.m_enabled)
                    g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, false, 0.0f);
            }
            return;
        }
        if (g_game.input.MenuBack(0)) {
            g_fe_557A68 = 3;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 4;
            PlayFeBackSound();
        }
        return;
    case 1: {
        if (g_game.input.MenuLeft(0)) {
            w.Func_CE080();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuRight(0)) {
            w.Func_CE140();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            w.Func_CE200();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuDown(0)) {
            w.Func_CE250();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            w.Func_CF2E0(w.m_page.type, w.m_page.index);
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed12(0)) {
            w.Func_CDF80();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed13(0)) {
            g_sfx.PlayKbSelect();
            w.SelectPage2();
            return;
        }
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[14].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                w.SelectPage3();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[15].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                w.SelectPage4();
                return;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayKbDelete();
            FinishForm();
        }
        return;
    }
    case 3:
        CLobbyClient *lobby = &g_netSession.m_lobby;    // a virtual call (slot 3), not devirtualised
        switch (lobby->GetRequestStatus()) {
        case 0:
            return;
        case 2:
            g_fe_557A6C = g_game.input.m_b38;
            g_fe_557A68 = 1;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            if (!g_sfx.m_started) {
                g_sfx.m_started = true;
                if (g_sfx.m_enabled)
                    g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, false, 0.0f);
            }
            return;
        case 1: {
            int code = g_netSession.m_lobby.m_resultCount;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_aborted = true;
            s->state = 2;
            g_widgetMgr.m_w0E70.Func_CCC90();
            const unsigned short **strings = g_textBank->strings;
            const unsigned short *text = strings[g_netSession.ErrorTextId(code)];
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
        return;
    }
}

// FUNCTION: 0x0008e8d0?Func_8E8D0@COnlineScreen3AC02C@@ (NONMATCHING ~116 of ~446 lines differ: the game keeps ONE prompt tail (text in EBP) at the last-char e-mail copy with the strchr-failure copy after the ret jumping back into it; ours merges the tail at the last copy and keeps text in ECX, and the length-fail tail uses EDI/EBP swapped; tried: goto prompt with break/badmail label, g_fe_550E8C escape (fixed the store order))
// The typed text was accepted: stores it in the field the form is on (0 name, 1 password, 2 its
// confirmation, 3 e-mail) and checks it. A bad entry shows a message; otherwise the form can go on.
void COnlineScreen3AC02C::Func_8E8D0()
{
    SEaFormView *s = (SEaFormView *)this;
    const unsigned short *text;
    if (s->state != 1)
        return;
    switch (s->count) {
    case 0:
        UnicodeToUtf8(g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4), s->account->name, 0x20);
        WStrNCpy(s->text[0], g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4), 0x20);
        g_widgetMgr.m_w0B9C.SetItemOn(0, false);
        if (strlen(s->account->name) <= 16 && strlen(s->account->name) >= 4) {
            if (s->account->name[0] < '0' || s->account->name[0] > '9')
                goto ok;
            s->state = 2;
            g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
            text = g_textBank->strings[0x3D5];
        } else {
            s->state = 2;
            g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
            text = g_textBank->strings[0x3D4];
        }
        goto prompt;
    case 1: {
        UnicodeToUtf8(g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4), s->account->password, 0x20);
        unsigned i;
        for (i = 0; i < strlen(s->account->password); i++)
            s->text[1][i] = '*';
        s->text[1][i] = 0;
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[1].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(1, false, g_fe_572104[type]);
        g_widgetMgr.m_w0F40.Raw<bool>(0x1C) = false;
        if (strlen(s->account->password) <= 16 && strlen(s->account->password) >= 4) {
            g_widgetMgr.m_w0F40.Raw<bool>(0x1C) = false;
            if (strlen(s->account->password) == 0)
                goto ok;
            if (strlen(s->confirm) == 0)
                goto ok;
            if (_stricmp(s->account->password, s->confirm) == 0)
                goto ok;
            s->state = 2;
            g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
            text = g_textBank->strings[0x3D7];
            goto prompt;
        }
        s->state = 2;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        {
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text2 = strings[0x3D6];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[2].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
            if (g_promptButtons[2].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(2, text2, button1, button2, 0, false);
        }
        goto check;
    }
    case 2: {
        UnicodeToUtf8(g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4), s->confirm, 0x20);
        unsigned i;
        for (i = 0; i < strlen(s->confirm); i++)
            s->text[2][i] = '*';
        s->text[2][i] = 0;
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[2].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(2, false, g_fe_572104[type]);
        if (strlen(s->confirm) <= 16 && strlen(s->confirm) >= 4) {
            g_widgetMgr.m_w0F40.Raw<bool>(0x1C) = false;
            if (strlen(s->account->password) == 0)
                goto ok;
            if (strlen(s->confirm) == 0)
                goto ok;
            if (_stricmp(s->account->password, s->confirm) == 0)
                goto ok;
            s->state = 2;
            g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
            text = g_textBank->strings[0x3D7];
            goto prompt;
        }
        s->state = 2;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        {
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text2 = strings[0x3D6];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[2].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
            if (g_promptButtons[2].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(2, text2, button1, button2, 0, false);
        }
        goto check;
    }
    case 3: {
        UnicodeToUtf8(g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4), s->account->email, 0x40);
        WStrNCpy(s->text[3], g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4), 0x40);
        g_widgetMgr.m_w0B9C.SetItemOn(3, false);
        if (strlen(s->account->email) < 6) {
            s->state = 2;
            g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
            text = g_textBank->strings[0x3D8];
            goto prompt;
        }
        if (strchr(s->account->email, '.')) {
            if (strchr(s->account->email, '@')) {
                if (s->account->email[strlen(s->account->email) - 1] != '.') {
                    if (s->account->email[strlen(s->account->email) - 1] != '@')
                        goto ok;
                }
                s->state = 2;
                g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
                text = g_textBank->strings[0x3D9];
                break;
            }
        }
        goto badmail;
    }
    default:
        goto ok;
    }
prompt: {
        const unsigned short *const *strings = g_textBank->strings;
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[2].first <= 9)
            button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
        if (g_promptButtons[2].second <= 9)
            button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
        g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
    }
    CheckForm();
    return;
badmail:
    s->state = 2;
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    text = g_textBank->strings[0x3D9];
    goto prompt;
ok:
    s->state = 0;
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
check:
    g_widgetMgr.m_w0B9C.SetItemEnabled(6, IsFormValid());       // CheckForm, expanded here
}

// FUNCTION: 0x00090a80 ?Slot1@COnlineScreen3ABF3C@@
void COnlineScreen3ABF3C::Slot1()
{
    if (g_fe_57C1C4) {
        g_onlineFree(g_fe_57C1C4);
        g_fe_57C1C4 = 0;
    }
    if (g_fe_57C1B8) {
        ProtoHttpDestroy(g_fe_57C1B8);
        g_fe_57C1B8 = 0;
    }
    if (m_text)
        g_onlineFree(m_text);
}

// FUNCTION: 0x00090ad0 ?ClampDay@COnlineScreen3ABF3C@@
// Wraps the entered day into the shown month (a leap February has one day more).
void COnlineScreen3ABF3C::ClampDay()
{
    SEaDate *date = m_date;
    int year = date->year;
    if (year % 400 == 0 || (year % 100 != 0 && year % 4 == 0)) {
        if (date->month - 1 == 1) {
            if (date->day < m_minDay) {
                date->day = m_maxDay + 1;
                return;
            }
            if (date->day > (unsigned)(m_maxDay + 1))
                date->day = m_minDay;
            return;
        }
    }
    if (date->day < m_minDay) {
        date->day = m_maxDay;
        return;
    }
    if (m_date->day > g_eaMonthDays[m_date->month])
        date->day = m_minDay;
}

// FUNCTION: 0x00090b80 ?ClampMonth@COnlineScreen3ABF3C@@
// Wraps the entered month into 1-12 and loads the month's length.
void COnlineScreen3ABF3C::ClampMonth()
{
    if (m_date->month < 1)
        m_date->month = 12;
    if (m_date->month > 12)
        m_date->month = 1;
    m_maxDay = g_eaMonthDays[m_date->month];
}

// FUNCTION: 0x00090f20 ?IsEmailValid@COnlineScreen3ABF3C@@
// At least six characters, containing a '.' and an '@', and ending in neither.
bool COnlineScreen3ABF3C::IsEmailValid()
{
    if (strlen(m_date->email) >= 6) {
        if (strchr(m_date->email, '.')) {
            if (strchr(m_date->email, '@')) {
                if (m_date->email[strlen(m_date->email) - 1] != '.') {
                    if (m_date->email[strlen(m_date->email) - 1] != '@')
                        return true;
                }
            }
        }
    }
    return false;
}

// FUNCTION: 0x00090f00 ?CheckEmail@COnlineScreen3ABF3C@@
void COnlineScreen3ABF3C::CheckEmail()
{
    g_widgetMgr.m_w0B9C.SetItemEnabled(1, IsEmailValid());
}

// FUNCTION: 0x00090eb0 ?FinishEmail@COnlineScreen3ABF3C@@
void COnlineScreen3ABF3C::FinishEmail()
{
    if (m_state == 1) {
        m_state = 6;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        g_widgetMgr.m_w0F40.Raw<bool>(0x1C) = false;
        g_widgetMgr.m_w0B9C.SetItemEnabled(1, IsEmailValid());
    }
}

// FUNCTION: 0x0008ef30 ?IsFormValid@COnlineScreen3AC02C@@
// A name of 4-16 characters not starting with a digit, a password of 4-16 characters repeated in
// the confirmation field, and a plausible e-mail address.
bool COnlineScreen3AC02C::IsFormValid()
{
    if (strlen(m_account->name) >= 4) {
        if (strlen(m_account->name) <= 16) {
            if (m_account->name[0] < '0' || m_account->name[0] > '9') {
                if (strlen(m_account->password) <= 16) {
                    if (strlen(m_account->password) >= 4) {
                        if (strlen(m_confirm) <= 16) {
                            if (strlen(m_confirm) >= 4) {
                                if (_stricmp(m_account->password, m_confirm) == 0) {
                                    if (strlen(m_account->email) >= 6) {
                                        if (strchr(m_account->email, '.')) {
                                            if (strchr(m_account->email, '@')) {
                                                if (m_account->email[strlen(m_account->email) - 1] != '.') {
                                                    if (m_account->email[strlen(m_account->email) - 1] != '@')
                                                        return true;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return false;
}

// FUNCTION: 0x0008ef10 ?CheckForm@COnlineScreen3AC02C@@
void COnlineScreen3AC02C::CheckForm()
{
    g_widgetMgr.m_w0B9C.SetItemEnabled(6, IsFormValid());
}

// FUNCTION: 0x0008eec0 ?FinishForm@COnlineScreen3AC02C@@
void COnlineScreen3AC02C::FinishForm()
{
    if (m_state == 1) {
        m_state = 0;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        g_widgetMgr.m_w0F40.Raw<bool>(0x1C) = false;
        g_widgetMgr.m_w0B9C.SetItemEnabled(6, IsFormValid());
    }
}

// Text ids and option codes of the date-of-birth screen's lists (.rdata 0x392C60-0x392D5C).
static const int s_monthIds[12] = { 0x3ff, 0x400, 0x401, 0x402, 0x403, 0x404, 0x405, 0x406, 0x407, 0x408, 0x409, 0x40a };
static const int s_dayIds[2] = { 0x3df, 0x3e0 };
static const int s_countryIds[11] = { 0x3e2, 0x3e3, 0x3e4, 0x3e5, 0x3e6, 0x3e7, 0x3e8, 0x3e9, 0x3ea, 0x3eb, 0x3ec };
static const char s_countryCodes[11][3] = { "us", "uk", "nl", "fr", "de", "it", "ja", "ko", "pt", "es", "sv" };
static const int s_languageIds[10] = { 0x3ee, 0x3ef, 0x3f0, 0x3f1, 0x3f2, 0x3f3, 0x3f4, 0x3f5, 0x3f6, 0x3f7 };
static const char s_languageCodes[10][3] = { "nl", "en", "fr", "de", "it", "ja", "ko", "pt", "es", "sv" };

// Layout of the date-of-birth screen (COnlineScreen3ABF3C) as 0x8F080 fills it.
struct SEaDobView
{
    char           m_00[4];
    SMenuBody      body[9];             // +0x04 the menu bodies handed to CB3VOptionsSelectComponent::Func_EF170
    unsigned short count;               // +0xB8 (header)
    unsigned short columns;             // +0xBA
    SEaDate       *date;                // +0xBC
    unsigned short minDay;              // +0xC0
    unsigned short maxDay;              // +0xC2
    unsigned short minYear;             // +0xC4
    unsigned short maxYear;             // +0xC6
    char           m_c8[4];
    int            m_cc;                // +0xCC
    unsigned short *typed;              // +0xD0
    int            m_d4;                // +0xD4
    char           m_d8[4];
    char           state;               // +0xDC
    char           m_dd[7];
    char           country;             // +0xE4
    char           language;            // +0xE5
    char           m_e6;                // +0xE6
};

void StartEaTosDownload();

// A numeric-range body: items = {min, max}, style = the span.
static __forceinline void FillRangeBody(SMenuBody *b, const unsigned short *title, unsigned short *range)
{
    b->title = title;
    b->items = range;
    b->style = (unsigned char)(range[1] - range[0]);
    b->kind = 5;
    b->m_0e = 0;
    b->m_10 = 0;
    b->m_04 = 0;
}

// FUNCTION: 0x0008f080
// The day/year bodies go through the FillRangeBody helper; open-coded they schedule the leas differently.
// Makes the date-of-birth screen current and fills its menu: month, day, year, country, language
// (preselected from the codes in the account record) and the two flags.
bool __stdcall EaDobShow(COnlineScreen3ABF3C *screen)
{
    SEaDobView *s = (SEaDobView *)screen;
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = s;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    s->m_d4 = 0;
    s->m_cc = 0;
    {
        unsigned short *t = g_feTextHeap;
        g_feTextHeap += 0x40;
        s->typed = t;
        *t = 0;
    }
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x3DA]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x101, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    s->date = (SEaDate *)((char *)&g_menuFlow + 0x848);
    s->date->email[0] = 0;
    s->count = 0;
    s->columns = 9;
    FillBody(&s->body[0], g_textBank->strings[0x3DB], (void *)s_monthIds, 0xc, 4, 0);
    s->minDay = 1;
    s->maxDay = (unsigned short)g_eaMonthDays[s->date->month];
    s->minYear = 1900;
    s->maxYear = 2004;
    FillRangeBody(&s->body[1], g_textBank->strings[0x3DC], &s->minDay);
    FillRangeBody(&s->body[2], g_textBank->strings[0x3DD], &s->minYear);
    FillBody(&s->body[3], g_textBank->strings[0x3DE], (void *)s_dayIds, 2, 4, 0);
    FillBody(&s->body[4], g_textBank->strings[0x3E1], (void *)s_countryIds, 0xb, 4, 0);
    FillBody(&s->body[5], g_textBank->strings[0x3ED], (void *)s_languageIds, 0xa, 4, 0);
    FillBody(&s->body[6], g_textBank->strings[0x3C9], 0, 0, 0, 0);
    FillBody(&s->body[7], g_textBank->strings[0x3F8], 0, 0, 6, 0);
    FillBody(&s->body[8], g_textBank->strings[0x3F9], 0, 0, 0, ((char *)s->date)[0xD5] == 0);
    g_widgetMgr.m_w0B9C.Func_EF170((SMenuHeader *)&s->count, 240.0f, &s->body[0]);
    {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(0, (int)s->date->month - 1, g_fe_572104[type]);
    }
    {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[1].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(1, (int)s->date->day, g_fe_572104[type]);
    }
    {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[2].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(2, s->date->year, g_fe_572104[type]);
    }
    {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[3].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(3, (int)(((char *)s->date)[0xD4] == 0), g_fe_572104[type]);
    }
    for (int i = 0; i < 11; i++) {
        if (_stricmp((char *)s->date + 0xCC, s_countryCodes[i]) == 0) {
            s->country = (char)i;
            break;
        }
    }
    for (int i = 0; i < 10; i++) {
        if (_stricmp((char *)s->date + 0xCF, s_languageCodes[i]) == 0) {
            s->language = (char)i;
            break;
        }
    }
    {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[4].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(4, s->country, g_fe_572104[type]);
    }
    {
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[5].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(5, s->language, g_fe_572104[type]);
    }
    {
        int on = 0;
        if (g_widgetMgr.m_w0B9C.Items()[7].type == 6) {
            if (((char *)s->date)[0xD5] == 0)
                on = 1;
            g_widgetMgr.m_w0B9C.SetItem(7, on, g_fe_572104[6]);
        }
    }
    s->state = 0;
    s->m_e6 = 0;
    StartEaTosDownload();
    g_widgetMgr.m_w0F40.Func_CD7F0();
    return true;
}

// Layout of the date-of-birth screen (COnlineScreen3ABF3C) as Slot0 uses it.
struct SEaDobScreen
{
    char           m_00[4];
    SMenuBody      body[9];             // +0x04 the menu bodies (COption records)
    CFeListPos     list;                // +0xB8 cursor position and entry count (the menu header)
    SEaDate       *date;                // +0xBC
    unsigned short minDay;              // +0xC0
    unsigned short maxDay;              // +0xC2
    unsigned short minYear;             // +0xC4
    unsigned short maxYear;             // +0xC6
    CFeListPos     view;                // +0xC8 the terms text's scroll position and row count
    char          *m_cc;                // +0xCC the downloaded text (UTF-8)
    unsigned short *typed;              // +0xD0
    unsigned short *wide;               // +0xD4 the downloaded text (UTF-16)
    char           m_d8[4];
    char           state;               // +0xDC
    char           m_dd;                // +0xDD
    char           m_de[6];
    char           country;             // +0xE4
    char           language;            // +0xE5
    char           m_e6;                // +0xE6 the terms download has arrived
};
typedef char CheckEaDobState[offsetof(SEaDobScreen, state) == 0xDC ? 1 : -1];
typedef char CheckEaDobM_e6[offsetof(SEaDobScreen, m_e6) == 0xE6 ? 1 : -1];

// The terms text box (0x404C70-0x404C84, initialised data) and the TU's dynamically initialised values
// derived from it (0x56E370, 0x56E398).
static CVec2f s_boxPos   = { 48.0f, 96.0f };
static CVec2f s_boxSize  = { 544.0f, 304.0f };
static CVec2f s_boxPivot = { 0.5f, 0.0f };
static CVec2f s_scrollAnchor = { s_boxSize.x + s_boxPos.x + 8.0f, s_boxPos.y };
static float  s_scrollHeight = s_boxSize.y;

char *SkipBlockHeader(char *text);                      // 0x00104800

// Rewrites the menu's rows from the entered date (0xF0170 lays the bodies out again).
static __forceinline void RefreshDobMenu(SEaDobScreen *s)
{
    g_widgetMgr.m_w0B9C.Func_EF170((SMenuHeader *)&s->list, 240.0f, &s->body[0]);
    g_widgetMgr.m_w0B9C.SetItemOn(0, (int)s->date->month - 1);
    g_widgetMgr.m_w0B9C.SetItemOn(1, (int)s->date->day);
    g_widgetMgr.m_w0B9C.SetItemOn(2, s->date->year);
    g_widgetMgr.m_w0B9C.SetItemOn(3, (int)(((char *)s->date)[0xD4] == 0));
    g_widgetMgr.m_w0B9C.SetItemOn(4, (int)s->country);
    g_widgetMgr.m_w0B9C.SetItemOn(5, (int)s->language);
    g_widgetMgr.m_w0B9C.SetSeparatorOn(7, ((bool *)s->date)[0xD5]);
}

static __forceinline void SetViewRows(CFeListPos *v, unsigned short pos, unsigned short count)
{
    v->pos = pos;
    v->count = count;
}

// Builds the menu bodies again and shows them.
static __forceinline void RebuildDobMenu(SEaDobScreen *s)
{
    ((COption *)&s->body[0])->InitChoice(0x3DB, s_monthIds, 12, 0, 0);
    ((COption *)&s->body[1])->InitRange((const COptionRange *)&s->minDay, 0x3DC, 0, 0);
    ((COption *)&s->body[2])->InitRange((const COptionRange *)&s->minYear, 0x3DD, 0, 0);
    ((COption *)&s->body[3])->InitChoice(0x3DE, s_dayIds, 2, 0, 0);
    ((COption *)&s->body[4])->InitChoice(0x3E1, s_countryIds, 11, 0, 0);
    ((COption *)&s->body[5])->InitChoice(0x3ED, s_languageIds, 10, 0, 0);
    ((COption *)&s->body[6])->InitAction(0x3C9, 0, 0);
    ((SEaEntry *)&s->body[7])->Init(0x3F8, 0, 0);
    ((COption *)&s->body[8])->InitAction(0x3F9, ((char *)s->date)[0xD5] == 0, 0);
    SetViewRows(&s->list, 0, 9);
    RefreshDobMenu(s);
}

// Registers the entered account (the date-of-birth screen's accept): the birth date as YYYYMMDD, the
// gender letter, the country and language codes and the two opt-in flags.
// The caller passes the record and the two strings: they are locals of Slot0 itself (as locals of this helper
// they share the pads array's slots).
static __forceinline void RegisterEaAccount(SEaDobScreen *s, SLobbyAccount &account, char *born, char *gender, bool withParent)
{
    SEaDate *d = s->date;
    _snprintf(born, 9, "%4d%02d%02d", d->year, d->month, d->day);
    if (((char *)s->date)[0xD4])
        *(unsigned short *)gender = 'M';                // the letter and its terminator in one store
    else
        *(unsigned short *)gender = 'F';
    account.m_name = s->date->m_0c;
    account.m_password = (const char *)s->date + 0x2C;
    account.m_mail = (const char *)s->date + 0x4C;
    account.m_parentMail = withParent ? s->date->email : 0;
    account.m_born = born;
    account.m_gender = gender;
    account.m_from = (const char *)s->date + 0xCC;
    account.m_lang = (const char *)s->date + 0xCF;
    account.m_spamA = ((bool *)s->date)[0xD2];
    account.m_spamB = ((bool *)s->date)[0xD3];
    g_netSession.m_lobby.RegisterAccount(&account);
}

// FUNCTION: 0x0008f580 ?Slot0@COnlineScreen3ABF3C@@UAEXXZ
// i7o 640 -> MATCH: the stand-ins of its callees repaired first (the game's registers for the box's Setup, the scroll bar's Init
// and the Release calls; the real COption bodies; NumRows calls ceil), then the record and its two strings as locals here.
// Per-frame update of the date-of-birth screen in phase 5. First the terms download is polled; then by
// state: 0 the date list (up/down move, left/right edit the entry, accept on the last row creates the
// account or opens the terms), 1 the keyboard, 2 waits for the account request, 3 the error prompt,
// 4 waits for the terms, 5 shows them, 6 the parent's e-mail list. this = EBP.
void COnlineScreen3ABF3C::Slot0()
{
    CONV_ALIGN_NEED();                  // the original realigns (`and esp,-8`) with no local of its own
    SEaDobScreen *s = (SEaDobScreen *)this;
    if (g_feScreenPhase != 5)
        return;
    if (s->m_e6 == 0) {
        int length = g_netSession.m_lobby.ReceiveWebText();
        if (length < 0) {
            s->m_e6 = 1;
        } else if (length > 0) {
            s->m_cc = (char *)g_fe_57C1C4;
            s->m_cc[length - 1] = 0;
            if (*s->m_cc != 0) {
                char *body = SkipBlockHeader(s->m_cc);
                s->wide = (unsigned short *)g_onlineAlloc(length * 2 + 2, 0);
                Utf8ToUnicode(body, s->wide, length + 1);
            }
            s->m_e6 = 1;
        }
        if (length != 0)
            g_netSession.m_lobby.FreeWebText();
    }
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_w0F40;
    CPad *pads[kNumPads];
    SLobbyAccount account;
    char born[9];
    char gender[2];
    switch (s->state) {
    case 0:
        if (g_game.input.MenuUp(0) && s->list.Prev()
            || g_game.input.MenuDown(0) && s->list.Next()) {
            g_sfx.Func_141400();
            unsigned __int64 *d = (unsigned __int64 *)((char *)&g_widgetMgr.m_w0D80 + 0x10);
            if (s->list.pos == 8 && s->body[8].m_0e == 0 || s->list.pos == 6)
                g_widgetMgr.m_w0D80.Func_D5DA0(*d | 4, 3);
            else
                g_widgetMgr.m_w0D80.Func_D5DA0(*d & ~4ULL, 3);
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            g_sfx.Func_141440();
            switch (s->list.pos) {
            case 8: {
                if (s->body[8].m_0e != 0)
                    return;
                RegisterEaAccount(s, account, born, gender, false);
                s->state = 2;
                s->m_dd = 2;
                const unsigned short **strings = g_textBank->strings;
                const unsigned short *text = strings[0xA2];
                const unsigned short *button1 = 0;
                const unsigned short *button2 = 0;
                if (g_promptButtons[0].first <= 9)
                    button1 = strings[g_buttonTextIds[g_promptButtons[0].first]];
                if (g_promptButtons[0].second <= 9)
                    button2 = strings[g_buttonTextIds[g_promptButtons[0].second]];
                g_widgetMgr.m_w0E70.SetPromptTexts(0, text, button1, button2, 0xF, false);
                g_widgetMgr.m_w0D80.Release();
                s->m_dd = 0;
                return;
            }
            case 6: {
                g_widgetMgr.m_w0B9C.Release();
                if (s->m_e6 != 0) {
                    s->state = 5;
                    if (s->m_cc != 0 && *s->m_cc != 0)
                        g_widgetMgr.m_w4A70.Setup(&s_boxPos, &s_boxSize, s->wide, 0x65);
                    else
                        g_widgetMgr.m_w4A70.Setup(&s_boxPos, &s_boxSize, g_textBank->strings[0x3CB], 0x65);
                    SetViewRows(&s->view, 0, ((C_vt_003AB4D8 *)&g_widgetMgr.m_w4A70)->NumRows());
                    g_widgetMgr.m_w6078.Init((const CVec2 *)&s_scrollAnchor, (const CVec2 *)&s_boxPivot, &s->view, s_scrollHeight);
                    g_widgetMgr.m_w0D80.Func_D5DA0(0x109, 3);
                    g_widgetMgr.m_w4A70.PlaceCursor();
                    return;
                }
                s->state = 4;
                g_widgetMgr.m_w4A70.Setup(&s_boxPos, &s_boxSize, g_textBank->strings[0xBF7], 0x65);
                SetViewRows(&s->view, 0, ((C_vt_003AB4D8 *)&g_widgetMgr.m_w4A70)->NumRows());
                g_widgetMgr.m_w6078.Init((const CVec2 *)&s_scrollAnchor, (const CVec2 *)&s_boxPivot, &s->view, s_scrollHeight);
                g_widgetMgr.m_w0D80.Func_D5DA0(1, 3);
                return;
            }
            }
            return;
        }
        if (g_game.input.MenuBack(0)) {
            g_fe_557A68 = 3;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 4;
            PlayFeBackSound();
            return;
        }
        if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0)) {
            switch (s->list.pos) {
            case 0:
                if (g_game.input.MenuLeft(0))
                    s->date->month--;
                else if (g_game.input.MenuRight(0))
                    s->date->month++;
                ClampMonth();
                g_widgetMgr.m_w0B9C.SetItemOn(0, (int)s->date->month - 1);
                ClampDay();
                g_widgetMgr.m_w0B9C.SetItemOn(1, (int)s->date->day);
                return;
            case 1:
                if (g_game.input.MenuLeft(0))
                    s->date->day--;
                else if (g_game.input.MenuRight(0))
                    s->date->day++;
                ClampDay();
                g_widgetMgr.m_w0B9C.SetItemOn(1, (int)s->date->day);
                return;
            case 2:
                if (g_game.input.MenuLeft(0)) {
                    s->date->year--;
                    if ((unsigned)s->date->year < (unsigned)s->minYear)
                        s->date->year = s->maxYear;
                } else if (g_game.input.MenuRight(0)) {
                    s->date->year++;
                    if ((unsigned)s->date->year > (unsigned)s->maxYear)
                        s->date->year = s->minYear;
                }
                g_widgetMgr.m_w0B9C.SetItemOn(2, s->date->year);
                ClampDay();
                g_widgetMgr.m_w0B9C.SetItemOn(1, (int)s->date->day);
                return;
            case 3:
                if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
                    ((bool *)s->date)[0xD4] = ((bool *)s->date)[0xD4] == 0;
                if (((bool *)s->date)[0xD4])
                    g_widgetMgr.m_w0B9C.SetItemOn(3, false);
                else
                    g_widgetMgr.m_w0B9C.SetItemOn(3, true);
                return;
            case 4:
                if (g_game.input.MenuLeft(0)) {
                    if (--s->country < 0)
                        s->country = 10;
                } else if (g_game.input.MenuRight(0)) {
                    s->country = (s->country + 1) % 11;
                }
                g_widgetMgr.m_w0B9C.SetItemOn(4, (int)s->country);
                strncpy((char *)s->date + 0xCC, s_countryCodes[s->country], 3);
                return;
            case 5:
                if (g_game.input.MenuLeft(0)) {
                    if (--s->language < 0)
                        s->language = 9;
                } else if (g_game.input.MenuRight(0)) {
                    s->language = (s->language + 1) % 10;
                }
                g_widgetMgr.m_w0B9C.SetItemOn(5, (int)s->language);
                strncpy((char *)s->date + 0xCF, s_languageCodes[s->language], 3);
                return;
            case 7:
                ((bool *)s->date)[0xD5] = ((bool *)s->date)[0xD5] == 0;
                g_widgetMgr.m_w0B9C.SetSeparatorOn(7, ((bool *)s->date)[0xD5]);
                g_widgetMgr.m_w0B9C.SetItemEnabled(8, ((bool *)s->date)[0xD5]);
                return;
            }
        }
        return;
    case 2: {
        CLobbyClient *lobby = &g_netSession.m_lobby;    // a virtual call (slot 3), not devirtualised
        switch (lobby->GetRequestStatus()) {
        case 0:
            return;
        case 2:
            g_fe_557A68 = 1;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            g_fe_557A6C = g_game.input.m_b38;
            if (!g_sfx.m_started) {
                g_sfx.m_started = true;
                if (g_sfx.m_enabled)
                    g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, false, 0.0f);
            }
            return;
        case 1: {
            int code = g_netSession.m_lobby.m_resultCount;
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_aborted = true;
            if (code != -7) {
                s->state = 3;
                g_widgetMgr.m_w0E70.Func_CCC90();
                const unsigned short **strings = g_textBank->strings;
                const unsigned short *text = strings[g_netSession.ErrorTextId(code)];
                const unsigned short *button1 = 0;
                const unsigned short *button2 = 0;
                if (g_promptButtons[2].first <= 9)
                    button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
                if (g_promptButtons[2].second <= 9)
                    button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
                g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
                return;
            }
            g_fe_557A68 = 0x22;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            if (!g_sfx.m_started) {
                g_sfx.m_started = true;
                if (g_sfx.m_enabled)
                    g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, false, 0.0f);
            }
            return;
        }
        }
        return;
    }
    case 3:
        if (g_widgetMgr.m_w0E70.Poll(0, true) != 0)
            return;
        g_widgetMgr.m_w0E70.Func_CCC90();
        g_widgetMgr.m_w0B9C.Release();
        RebuildDobMenu(s);
        if (g_widgetMgr.m_w4A30.m_active)
            g_widgetMgr.m_w4A30.Release();
        s->state = 0;
        return;
    case 4:
        if (g_game.input.MenuBack(0)) {
            RefreshDobMenu(s);
            s->state = 0;
            g_widgetMgr.m_w0D80.Func_D5DA0(0x101, 3);
            g_widgetMgr.m_w4A70.Release();
            g_widgetMgr.m_w6078.Release();
            return;
        }
        if (s->m_e6 != 0) {
            s->state = 5;
            g_widgetMgr.m_w4A70.Release();
            if (*s->m_cc == 0)
                g_widgetMgr.m_w4A70.Setup(&s_boxPos, &s_boxSize, g_textBank->strings[0x3CB], 0x65);
            else
                g_widgetMgr.m_w4A70.Setup(&s_boxPos, &s_boxSize, s->wide, 0x65);
            g_widgetMgr.m_w4A70.PlaceCursor();
            SetViewRows(&s->view, 0, ((C_vt_003AB4D8 *)&g_widgetMgr.m_w4A70)->NumRows());
            g_widgetMgr.m_w6078.Release();
            g_widgetMgr.m_w6078.Init((const CVec2 *)&s_scrollAnchor, (const CVec2 *)&s_boxPivot, &s->view, s_scrollHeight);
            g_widgetMgr.m_w0D80.Func_D5DA0(0x109, 3);
        }
        return;
    case 5:
        if (g_game.input.MenuBack(0) || g_game.input.MenuAccept(0)) {
            g_netSession.m_lobby.FreeWebText();
            RefreshDobMenu(s);
            g_widgetMgr.m_w4A70.Release();
            s->state = 0;
            g_widgetMgr.m_w6078.Release();
            return;
        }
        if (g_game.input.MenuUp(0) && g_widgetMgr.m_w4A70.ScrollUp()) {
            int pos = s->view.pos;
            SetViewRows(&s->view, pos - 1, ((C_vt_003AB4D8 *)&g_widgetMgr.m_w4A70)->NumRows());
            return;
        }
        if (g_game.input.MenuDown(0) && g_widgetMgr.m_w4A70.ScrollDown()) {
            int pos = s->view.pos;
            SetViewRows(&s->view, pos + 1, ((C_vt_003AB4D8 *)&g_widgetMgr.m_w4A70)->NumRows());
        }
        return;
    case 6:
        if (g_game.input.MenuUp(0) && s->list.Prev()
            || g_game.input.MenuDown(0) && s->list.Next()) {
            g_sfx.Func_141400();
            unsigned __int64 *d = (unsigned __int64 *)((char *)&g_widgetMgr.m_w0D80 + 0x10);
            if (s->list.pos == 1 && s->body[1].m_0e == 0)
                g_widgetMgr.m_w0D80.Func_D5DA0(*d | 4, 3);
            else
                g_widgetMgr.m_w0D80.Func_D5DA0(*d & ~4ULL, 3);
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            g_sfx.Func_141440();
            switch (s->list.pos) {
            case 1: {
                if (s->body[1].m_0e != 0)
                    return;
                RegisterEaAccount(s, account, born, gender, true);
                s->state = 2;
                s->m_dd = 2;
                const unsigned short **strings = g_textBank->strings;
                const unsigned short *text = strings[0xA2];
                const unsigned short *button1 = 0;
                const unsigned short *button2 = 0;
                if (g_promptButtons[0].first <= 9)
                    button1 = strings[g_buttonTextIds[g_promptButtons[0].first]];
                if (g_promptButtons[0].second <= 9)
                    button2 = strings[g_buttonTextIds[g_promptButtons[0].second]];
                g_widgetMgr.m_w0E70.SetPromptTexts(0, text, button1, button2, 0xF, false);
                g_widgetMgr.m_w0D80.Release();
                return;
            }
            }
            return;
        }
        if (g_game.input.MenuBack(0)) {
            g_widgetMgr.m_w0B9C.Release();
            RebuildDobMenu(s);
            g_widgetMgr.m_w4A30.Release();
            s->state = 0;
            break;                      // not return: decides which of the two equal tails (case 3's) VC keeps
        }
        if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0)) {
            if (s->list.pos != 0)
                return;
            s->state = 1;
            if (g_widgetMgr.m_w0AC4.m_active)
                g_widgetMgr.m_w0AC4.Release();
            w.Func_CDDD0(true, 0);
            w.Func_D0120(0x281);
            w.SetTextUtf8(s->date->email, false);
            return;
        }
        return;
    case 1: {
        if (g_game.input.MenuLeft(0)) {
            w.Func_CE080();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuRight(0)) {
            w.Func_CE140();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            w.Func_CE200();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuDown(0)) {
            w.Func_CE250();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            w.Func_CF2E0(w.m_page.type, w.m_page.index);
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed12(0)) {
            w.Func_CDF80();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed13(0)) {
            g_sfx.PlayKbSelect();
            w.SelectPage2();
            return;
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[14].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                w.SelectPage3();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[15].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                w.SelectPage4();
                return;
            }
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayKbDelete();
            FinishEmail();
        }
        return;
    }
    }
}

// FUNCTION: 0x00090bc0
// Starts downloading the terms text: from the URL in the lobby configuration, or the default.
void StartEaTosDownload()
{
    char url[0x100] = "";
    const char *source = "http://msgconn.beta.ea.com/easo/cso05/pub/TOSAC.txt";
    CLobbyClient *lobby = &g_netSession.m_lobby;
    lobby->GetTosUrl(url, sizeof(url));
    if (url[0])
        source = url;
    g_fe_57C1B8 = ProtoHttpCreate(0x2000);
    lobby->m_webReceived = 0;
    lobby->m_webSize = 0;
    lobby->m_webPollsLeft = 0x708;
    ProtoHttpGet(g_fe_57C1B8, source, 3);
    g_fe_57C1C4 = 0;
}

extern float g_fe_572104[];                     // 0x00572104 the scale per item type
extern unsigned short *g_feTextHeap;            // 0x00559278

// The e-mail check's message box (text with the prompt's two buttons); 0x90C50 expands it in three arms,
// one of them reading the text by id inside (esc253, from ddc).
static __forceinline void ShowEmailPrompt(const unsigned short *text)
{
    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[2].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
    if (g_promptButtons[2].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
    g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
}

static __forceinline void ShowEmailPromptId(int id)
{
    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *text = strings[id];
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[2].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
    if (g_promptButtons[2].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
    g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
}

// FUNCTION: 0x00090c50 ?Func_90C50@COnlineScreen3ABF3C@@ (NONMATCHING w54b: the game's arms 1 and 2 are one text web (EDI in both: `mov edi,[eax+0xf60]` / `[eax+0xf64]` then a shared tail at 0x90E4D, button indices in EBX) while arm 3 (own expansion) has the index in EDI, text in EBX; a probe with a shared `const unsigned short *text` assigned in arms 1 and 2 and one ShowEmailPrompt(text) after them (valid path through a goto, not applied) still gave text EBX (51: the phi does not raise the web's rank); score 11 (esc253, was 49): ddc's if/else-if arms with ShowEmailPrompt/ShowEmailPromptId helpers; left: text EBX vs game EDI and the button index register swapped (ddc 11 too); button2-first in the helper 13; esc276: FeSetPrompt / FE_SET_PROMPT_DIRECT in all three arms, a `bool ok` local for the tail: all 11 (note the tail loads ESI before EDI=1, CheckEmail 0x90F00 the other way round). Older note: differs only in register allocation: shared prompt tail has text in EBX/button idx in EDI (game: EDI/EBX), strchr args in EAX (game EDX); tried: CheckEmail call vs expanded, text local shared vs duplicated, goto layouts, button2 declared before button1 in the tail (51 -> 49); suspect: the prompt arms are separate copies merged late, or FeSetPrompt-style helper expansion; best score 49)
// The e-mail was typed: copies it into the date record and checks it. Too short, no '.' or '@', or ending
// in one of them shows a message; otherwise the form can go on.
// esc326 class: register tie (text EBX/EDI and the button index swapped; the tail's ESI-before-EDI set-up of
// SetItemEnabled follows from it: CheckEmail 0x90F00 sets EDI first, as the esc293 rule says); skip class.
// f38w (11, unchanged): the arm form does not reach the code at all: a function-scope `text` assigned per arm, a
// per-arm text local, a strings local, ShowEmailPromptId(id) in all three arms, ShowEmailPrompt(text) in all three
// and an `int id` local all build the same 11. Arm 3 differs from arms 1 and 2 in the game by more than registers
// (first-button load before the strings load, `push 2` before the this set-up), which ours reproduces from context
// alone, so arms 1 and 2 are probably ONE expansion in the game (text a two-definition value: EDI, taken before the
// button index); one shared ShowEmailPrompt(text) after the arms still has text in EBX here (51, needs a goto).
void COnlineScreen3ABF3C::Func_90C50()
{
    if (m_state != 1)
        return;
    if (m_phase != 0)
        goto valid;
    UnicodeToUtf8(g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4), m_date->email, 0x40);
    WStrNCpy(m_typed, g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4), 0x40);
    {
        // SetItemOn(0, false), expanded in the game's copy
        unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(0, false, g_fe_572104[type]);
    }
    if (strlen(m_date->email) < 6) {
        m_state = 3;
        m_dd = 3;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        ShowEmailPrompt(g_textBank->strings[0x3D8]);
    } else if (strchr(m_date->email, '.') && strchr(m_date->email, '@')) {
        if (m_date->email[strlen(m_date->email) - 1] != '.' && m_date->email[strlen(m_date->email) - 1] != '@') {
        valid:
            m_state = 6;
            g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        } else {
            m_state = 3;
            m_dd = 3;
            g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
            ShowEmailPromptId(0x3D9);
            CheckEmail();
            return;
        }
    } else {
        m_state = 3;
        m_dd = 3;
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        ShowEmailPrompt(g_textBank->strings[0x3D9]);
    }
    g_widgetMgr.m_w0B9C.SetItemEnabled(1, IsEmailValid());      // CheckEmail, expanded here
}
