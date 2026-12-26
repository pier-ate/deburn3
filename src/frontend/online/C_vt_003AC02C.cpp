// C_vt_003AC02C: the game's source file of row 246 of config/xcu/header_profiles.csv. Part of eatos.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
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
#include "core/consts/oldnames.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 246 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants246(float r) { return r * krPopupWidth; }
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

extern float g_fe_572104[];                     // 0x00572104 the scale per item type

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

// A field was refused: closes the keyboard and shows message `id`.
static __forceinline void BadEntry(SEaFormView *s, int id)
{
    s->state = 2;
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    FeSetPrompt(2, g_textBank->strings[id], 0, false);
}

extern float g_fe_572104[];                     // 0x00572104 the scale per item type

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

// FUNCTION: 0x0008dca0
// Makes the second terms (account form) screen current: text buffers for the name, the masked password
// and confirmation and the e-mail, then the form's menu.
bool __stdcall EaFormShow(COnlineScreen3AC02C *screen, bool flag)
{
    SEaFormView *s = (SEaFormView *)screen;
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = s;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    s->flag = flag;
    {
        unsigned short *t = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x20;
        s->text[0] = t;
        *t = 0;
    }
    {
        unsigned short *t = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x20;
        s->text[1] = t;
        *t = 0;
    }
    {
        unsigned short *t = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x20;
        s->text[2] = t;
        *t = 0;
    }
    {
        unsigned short *t = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x40;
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
    if (g_feFade.m_phase != 5)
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
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.m_b38;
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
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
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
            w.Func_CF2E0(w.m_page);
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
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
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

// FUNCTION: 0x0008e8d0 ?Func_8E8D0@COnlineScreen3AC02C@@
// j1o 10 -> MATCH: cases 1 and 2 each end in their own SetItemEnabled + return instead of `goto check`. VC merges the
// copies backwards, so the call's ESI / EDI set-up comes out in the game's order, and the prompt text moves to EDI.
// (Older: i8o 142 -> 10: BadEntry expanded per error, CheckForm and return in each arm instead of one hand-made tail (VC merges them as the game does). Left: the length failures' text / button index in EDI / EBP (ours swapped), ESI / EDI set-up order before the last SetItemEnabled. History: ~116 of ~446 lines differ: the game keeps ONE prompt tail (text in EBP) at the last-char e-mail copy with the strchr-failure copy after the ret jumping back into it; ours merges the tail at the last copy and keeps text in ECX, and the length-fail tail uses EDI/EBP swapped; tried: goto prompt with break/badmail label, g_fe_550E8C escape (fixed the store order))
// The typed text was accepted: stores it in the field the form is on (0 name, 1 password, 2 its
// confirmation, 3 e-mail) and checks it. A bad entry shows a message; otherwise the form can go on.
void COnlineScreen3AC02C::Func_8E8D0()
{
    SEaFormView *s = (SEaFormView *)this;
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
            BadEntry(s, 0x3D5);
            CheckForm();
            return;
        } else {
            BadEntry(s, 0x3D4);
            CheckForm();
            return;
        }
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
            BadEntry(s, 0x3D7);
            CheckForm();
            return;
        }
        BadEntry(s, 0x3D6);
        g_widgetMgr.m_w0B9C.SetItemEnabled(6, IsFormValid());   // CheckForm, expanded here
        return;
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
            BadEntry(s, 0x3D7);
            CheckForm();
            return;
        }
        BadEntry(s, 0x3D6);
        g_widgetMgr.m_w0B9C.SetItemEnabled(6, IsFormValid());   // CheckForm, expanded here
        return;
    }
    case 3: {
        UnicodeToUtf8(g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4), s->account->email, 0x40);
        WStrNCpy(s->text[3], g_widgetMgr.m_w0F40.Raw<const unsigned short *>(0x30D4), 0x40);
        g_widgetMgr.m_w0B9C.SetItemOn(3, false);
        if (strlen(s->account->email) < 6) {
            BadEntry(s, 0x3D8);
            CheckForm();
            return;
        }
        if (!strchr(s->account->email, '.') || !strchr(s->account->email, '@')) {
            BadEntry(s, 0x3D9);
            CheckForm();
            return;
        }
        if (s->account->email[strlen(s->account->email) - 1] != '.' && s->account->email[strlen(s->account->email) - 1] != '@')
            goto ok;
        BadEntry(s, 0x3D9);
        CheckForm();
        return;
    }
    default:
        goto ok;
    }
ok:
    s->state = 0;
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    g_widgetMgr.m_w0B9C.SetItemEnabled(6, IsFormValid());       // CheckForm, expanded here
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

// FUNCTION: 0x0008ef10 ?CheckForm@COnlineScreen3AC02C@@
void COnlineScreen3AC02C::CheckForm()
{
    g_widgetMgr.m_w0B9C.SetItemEnabled(6, IsFormValid());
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
