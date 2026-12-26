// The online lobby menu object at 0x564490 (config/tu_split.csv tu 264, 0xA6EE0-0xA9560,
// .CRT$XCU segment 250: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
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
#include "core/consts/highlightfade.h"
#include "core/consts/oldnames.h"
#include "frontend/online/screens_online_004.h"
#include <string.h>
#include "audio/sfxplayer.h"
#include "cg1/unicode.h"
#include "frontend/screenmgr.h"          // g_feFade
#include "frontend/feicons.h"            // CFeSpriteDef::SetupAnchoredRect
#include "net/fesprites.h"               // CFeSpriteSetup::SetupPanelEx
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/online/screens_C_vt_003ABE14.h"   // OnlineShowPrompt
#include "frontend/online/screens_C_vt_003ABF04.h"   // g_feFade.m_strings.m_next
#include "frontend/online/screens_C_vt_003ABF34.h"   // OnPlayerName
#include "frontend/online/onlinefe.h"                // g_buddyClient, g_onlineLocales
#include "frontend/C_vt_003AB540.h"
#include "cg1/wstring.h"
#include "cg1/buddyclient.h"
#include "net/netsession_min.h"
#include "core/textbank.h"
#include "game/raceobj.h"
#include "core/conv.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 263 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krListIndent = 8.0f;

const CVec2 kListAnchor(32.0f, 128.0f);                                 // 0x00405870
const CVec2 kListSize(241.0f, 240.0f);                                  // 0x00405878
const CVec2 kListPivot(0.5f, 0.0f);                                     // 0x00405880
const CVec2 kScrollBarAnchorValue(kListAnchor.x + kListSize.x + 8.0f, kListAnchor.y); // 0x0056EEF0 281 128
const float krScrollBoxHeight = kListSize.y;                            // 0x0056EF10 240
const float krItemExtentX = krTilePixels * 12.0f;                       // 0x0056EEFC 192

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants263(float r) { return r * krPopupWidth; }


// The lobby's name callback, in a helper of its own as in C_vt_003ABF34.cpp: Open has an aligned entry, and with the address
// taken in Open itself OnPlayerName 0x9F790 pads its frame by 4 in the whole-program link.
static __forceinline void SetNameCallback(void *screen)
{
    g_netSession.m_lobby.m_buddyCb[0] = (int)OnPlayerName;
    g_netSession.m_lobby.m_buddyCb[1] = (int)screen;
}
#include "core/vec2init.h"

// FUNCTION: 0x000a6ee0 ?Open@COnlineScreen3ABDF4@@QAE_NXZ
// (esc126: HarnessOpen calls Open after ALIGN_PROVIDER(), the game's caller 0x6EEE0 being realign8; `wide` is [100];
// esc128: the last register, Func_A86D0's this in EAX, came from addressing A86D0's tables from `this`.)
// Becomes the current screen: reserves the row texts, shows the lobby's name and the page widgets,
// resets the menu and (unless the buddy client is in state 6) logs the player in to the buddy service
// under the lobby name.
bool COnlineScreen3ABDF4::Open()
{
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    unsigned short **row = m_rows;
    int n = 9;
    do {
        unsigned short *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x20;
        *row = text;
        row++;
        n--;
    } while (n != 0);
    unsigned short *text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x20;
    m_454 = text;
    text = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x20;
    m_458 = text;
    Utf8ToUnicode(g_netSession.m_lobby.m_room + 0x1C, m_458, 0x20);
    g_widgetMgr.m_w0A98.SetText(14, m_458);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w4160.Func_C1970(1);
    SetNameCallback(this);
    g_widgetMgr.m_w0F40.Func_CD7F0();
    ResetMenu();
    Func_A86D0();

    const unsigned short *format = g_textBank->strings[0xBF1];
    struct { unsigned short text[30]; const unsigned short *override; } lobbyName;
    lobbyName.override = 0;
    Utf8ToUnicode(g_netSession.m_lobby.m_room + 0x1C, lobbyName.text, 30);
    const unsigned short *name = lobbyName.override;
    if (name == 0)
        name = lobbyName.text;
    unsigned short wide[100];
    WStrFormat(wide, format, name, 0, 0, 0);
    char user[104];
    char password[104];
    UnicodeToUtf8(wide, user, 100);
    UnicodeToUtf8(g_textBank->strings[0xBF3], password, 100);
    const char *locale = g_onlineLocales[g_language];
    strncpy(g_buddyClient.m_user, user, 100);
    strncpy(g_buddyClient.m_password, password, 100);
    strncpy(g_buddyClient.m_locale, locale, 3);
    if (g_buddyClient.m_state != BUDDYSTATE_6) {
        g_buddyClient.m_state = BUDDYSTATE_ONLINE;
        BuddyApiLogin(g_buddyClient.m_ref, g_buddyClient.m_password, g_buddyClient.m_locale);
        BuddyApiPresence(g_buddyClient.m_ref, 1, g_buddyClient.m_presence, &g_buddyClient, 0);
    }
    return true;
}

// FUNCTION: 0x000a7130 ?Slot0@COnlineScreen3ABDF4@@
// The per-frame update: dispatches on the menu state once the screen is fully faded in.
void COnlineScreen3ABDF4::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    switch ((unsigned char)m_state) {
    case STATE_MENU:
    case STATE_WAITING:
        UpdateMenu();
        return;
    case STATE_1:
        Func_A7410();
        return;
    case STATE_GAMELIST:
        Func_A76D0();
        return;
    case STATE_3:
        Func_A7A00();
        return;
    case STATE_4:
        PollLeavePrompt();
        return;
    case STATE_5:
        Func_A9120();
        return;
    case STATE_6:
        PollPrompt6();
        return;
    case STATE_7:
        Func_A8F80();
        return;
    case STATE_LEAVEPROMPT:
        PollLobbyRequest();
        break;
    }
}

// FUNCTION: 0x000a71e0 ?UpdateMenu@COnlineScreen3ABDF4@@
// States 0 and 9: the main menu (this EAX). Accept runs the selected entry, back asks to leave.
// Cases 0 and 1 each carry the whole accept tail: the duplicated zero stores (counted before the
// identical tails are merged) are what give the game its constant zero in EBX (esc50).
void COnlineScreen3ABDF4::UpdateMenu()
{
    if (m_state == STATE_WAITING) {
        // Called through a pointer: the game's call is virtual.
        CLobbyClient *lobby = &g_netSession.m_lobby;
        if (lobby->GetRequestStatus() == LOBBYREQ_PENDING)
            return;
        m_state = STATE_MENU;
    }
    if (g_game.input.MenuAccept(0)) {
        switch (m_list.pos) {
        case 0:
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            PlayFeStartSound();
            return;
        case 1:
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            PlayFeStartSound();
            return;
        case 2:
            CloseMenuWidget();
            Func_A80F0();
            g_sfx.Func_141440();
            return;
        case 3:
            CloseMenuWidget();
            Func_A8330();
            g_sfx.Func_141440();
            return;
        }
    } else if (g_game.input.MenuBack(0)) {
        m_state = STATE_LEAVEPROMPT;
        FeSetPrompt(0, g_textBank->strings[0xC3E], 0xf, false);
        g_netSession.m_lobby.MoveToLobby();
    } else if (g_game.input.MenuUp(0) && m_list.pos != 0) {
        m_list.pos--;
    } else if (g_game.input.MenuDown(0) && m_list.Next()) {
    } else if (g_game.input.MenuPressed10(0)) {
        g_feFade.m_result = 0x24;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000a7410 ?Func_A7410@COnlineScreen3ABDF4@@QAEXXZ
// State 1 (the page list is shown, first view): navigation of the 0xF40 widget by the pads and the menu
// buttons; back (any pad's sixth repeat) restores the saved state; the sixteenth button leaves the screen.
void COnlineScreen3ABDF4::Func_A7410()
{
    CONV_STACK_THIS();
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_w0F40;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[6].pressed) {
            RestoreState();
            return;
        }
    }
    if (g_game.input.MenuLeft(0)) {
        w.Func_CE080();
    playBack:
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
        return;
    }
    if (g_game.input.MenuRight(0)) {
        w.Func_CE140();
        goto playBack;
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
        w.SelectPage2();
        g_sfx.PlayKbSelect();
        return;
    }
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        bool pressed = false;
        if (p)
            pressed = p->menu.rep[14].pressed != 0;
        if (pressed) {
            w.SelectPage3();
            g_sfx.PlayKbSelect();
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
    if (g_game.input.MenuPressed10(0)) {
        bool started = g_sfx.m_started;
        float timer = g_feFadeDuration;
        g_feFade.m_result = 0x24;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = timer;
        g_feFade.m_phase = 3;
        if (!started) {                     // PlayFeStartSound
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
    }
}
bool OnlineMenuNameCallback(const char *name, int a1, int a2, int a3, int a4, int a5, int a6, int a7, COnlineScreen3ABDF4 *menu);

// CFeListPos::Next 0xCBDC0 as LTCG expanded it here.
static inline bool ListNextInline(CFeListPos *l)
{
    if (l->pos + 1 >= l->count)
        return false;
    l->pos++;
    return true;
}

// CFeListPos::SetCount as LTCG expanded it here; returns the clamped position, which the caller adds to the
// scroll (the game adds the register: mov dx,cx; add dx,[m_scroll]).
static inline unsigned short ListSetCountInline(CFeListPos *l, int n)
{
    unsigned short p = l->pos;
    l->count = (unsigned short)n;
    if (p >= n)
        p = (unsigned short)(n - 1);
    l->pos = p;
    return p;
}

// esc593 (esc577's sublink fix): Func_A76D0's frame is aligned in the game too (its by-value CVec4 colour copy
// temporaries), but its two direct CSfxPlayer::Play calls carried that aligned context down to FindSound
// 0x1C9E50, which lost its EBX id in the whole program (keep-ddmin culprit on the C_vt_003AD188 path). Called
// through this forceinline wrapper the path keeps EBX (esc575: wrap the calls, not the game's own objects).
static __forceinline void LobbyBackSound(bool loud)
{
    g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, loud, 0.0f);
}

// m10l (3): pos, scroll, top or shown copied out with memcpy 3-20; 7 forms.
// m12l (3): 16 forms of the clamp written out here 11-21 (the same 16 on 0xA3460, which parts at the same place: 2-16).
// m17s (19 forms, 3 holds): equal arms on the count or position stores 3; on the colour copy, prompt flags or scroll read 34-79.
// FUNCTION: 0x000a76d0 ?Func_A76D0@COnlineScreen3ABDF4@@QAEXXZ (MATCH m39x 3 -> 0, computed with tools/regorder.py --blocks: the block behind the clamp cut at `flags` lowers the key of `top` (80 -> 40) below that of `shown` and `cur`, both live past the sum. History: esc257:ddc's form, m_24/m_26 written through a CFeListPos view pointer with top = pos + scroll read after SetCount and the prompts widget in a local, 16 -> 3; left: the sum in AX where the game uses DX (regalloc only); view->pos vs m_24 = top same 3; esc128 tried before: q = p; q += scroll, short add, int p, a sum local; esc576: top from ListSetCountInline's return value (8; 35 stored directly), view declared before SetCount, scroll + pos (3), permuter 600 s mix (3); best score 3)
// m13l (3, unchanged): the game keeps `shown` (EAX) busy at `mov dx,cx`. Equal arms on the pos load, on shown and on the
// clamped cursor (0xA3460's form) 3-96: they take DX only with the clamp's own registers changed (16-23).
// f38t (3, unchanged): ListSetCountInline with the count store after the pos store 12 (the m_2a store leaves the
// cmp/jl pair, the sum stays in AX). Same idiom as 0xA0BF0's tail (scroll bar pos = cursor + scroll).
// f38w (3, unchanged): the view written by an inline setter (pos + scroll, total) with unsigned short / int
// parameters 3; `shown` reused for the Style index (to keep EAX busy over the sum) 3.
// State 2 (the game list): refreshes the nine rows from the lobby list, then handles the pads: up/down
// move the cursor (scrolling at the ends), accept asks for the picked name, back returns to the menu.
void COnlineScreen3ABDF4::Func_A76D0()
{
    CPad *pads[kNumPads];
    LobbyListUpdate(g_netSession.m_lobby.m_3f0);
    int total = LobbyListCount(g_netSession.m_lobby.m_3f0);
    if (m_scroll >= total)
        m_scroll = total - 1;
    m_468 = 0;
    m_464 = -1;
    g_netSession.m_lobby.ListPlayers(m_scroll, m_scroll + 8, (LobbyPlayerListCb)OnlineMenuRowCallback, this);
    for (int i = m_468; i < 9; i++)
        *m_rows[i] = 0;
    int shown = total - m_scroll;
    if (shown >= 9)
        shown = 9;
    unsigned short cur = ListSetCountInline(&m_gameList, shown);
    CFeListPos *view = (CFeListPos *)&m_24;     // m_24/m_26 = the scrolled view (pos, count)
    unsigned short top = (unsigned short)(m_gameList.pos + m_scroll);
    view->count = (unsigned short)total;
    view->pos = top;
    CB3PromptsComponent *pr = &g_widgetMgr.m_w0D80;
    // m39x: only for the match. All arms are equal and leave no code; the two tests keep `cur` (CX) and `shown` (EAX) busy
    // past the sum above, so `top` takes DX as in the original (0xA7797).
    unsigned __int64 flags = cur > (unsigned short)shown
        ? (cur ? pr->Raw<unsigned __int64>(0x10) | 4 : pr->Raw<unsigned __int64>(0x10) | 4)
        : (cur ? pr->Raw<unsigned __int64>(0x10) | 4 : pr->Raw<unsigned __int64>(0x10) | 4);
    Style(m_gameList.pos) = g_feFade.colour;
    if (pr->m_active) {
        CFeWidget *w = pr;
        w->Release();
    }
    pr->Func_D4700(flags, 3);
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[kMenuUp].pressed) {
            if (m_gameList.pos) {
                m_gameList.pos--;
                return;
            }
            if (m_scroll > 0) {
                m_scroll--;
                return;
            }
            goto done;
        }
    }
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[kMenuDown].pressed) {
            if (ListNextInline(&m_gameList))
                return;
            if (m_gameList.pos < total - m_scroll - 1) {
                m_scroll++;
                return;
            }
            goto done;
        }
    }
    if (g_game.input.MenuAccept(0)) {
        m_name[0] = 0;
        g_netSession.m_lobby.Vfn17(m_gameList.pos + m_scroll, (PlayerListCb)OnlineMenuNameCallback, this);
        if (m_name[0]) {
            CloseEntryWidgets();
            Func_A84A0();
        }
    } else if (g_game.input.MenuBack(0)) {
        CloseEntryWidgets();
        ResetMenu();
    } else if (g_game.input.MenuPressed10(0)) {
        bool started = g_sfx.m_started;
        float timer = g_feFadeDuration;
        g_feFade.m_result = 0x24;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = timer;
        g_feFade.m_phase = 3;
        if (!started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                LobbyBackSound(true);
            else
                LobbyBackSound(false);
        }
        return;
    }
done:
    Style(m_gameList.pos) = g_feFade.m_selected;
}

// FUNCTION: 0x000a7a00 ?Func_A7A00@COnlineScreen3ABDF4@@QAEXXZ
// (dds1: matches with ddc's body + g_graphicsManager.m_fontSmall escape; history: was NONMATCHING the game pushes ebx/ebp/esi/edi at entry and keeps zero in EBX and the constant 3 in EBP (flagsB loaded into EBP first, then mov ebp,3 reused for the three D4700 style args and the phase store); ours uses immediates, flagsB in EBX and no constant registers; switch table/case structure, callee conventions and the sound block follow the disassembly; tried: Release stand-in clobbering EAX/EDX (made it keep flags in callee-saved regs), named kPromptStyle constant)
// State 0 (the main menu): shows the hints of the picked item, and on accept runs it (join a game,
// the chat page, the add-buddy page, ...); back leaves, up/down move the cursor.
void COnlineScreen3ABDF4::Func_A7A00()
{
    unsigned __int64 hintFlags = g_widgetMgr.m_w0D80.Raw<unsigned __int64>(0x10);
    if (m_items[m_list.pos].enabled)
        hintFlags &= ~4ULL;
    else
        hintFlags |= 4;
    g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(hintFlags, 3);
    if (g_game.input.MenuAccept(0) && !m_items[m_list.pos].enabled) {
        switch (m_list.pos) {
        case 0:
            if (m_464 == m_gameList.pos) {
                g_feFade.m_result = 0x2C;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 3;
                PlayFeStartSound();
                return;
            }
            m_state = STATE_4;
            if (g_buddyClient.AskFriend(m_name, (BuddyDoneT)OnlinePromptCallbackA, this) == 0) {
                FeSetPrompt(0, g_textBank->strings[0x51], 0xF, false);
                g_widgetMgr.m_w0D80.Release();
            } else {
                FeSetPrompt(2, g_textBank->strings[0x53], 0, false);
                g_widgetMgr.m_w0D80.Release();
                g_widgetMgr.m_w0D80.Func_D4700(4, 3);
            }
            return;
        case 1:
            m_state = STATE_5;
            g_widgetMgr.m_w0F40.Func_CDDD0(true, 0);
            g_widgetMgr.m_w0F40.Func_D0120(0x27E);
            g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x105, 0xF);
            return;
        case 2:
            g_feFade.m_result = 0x2C;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            return;
        case 3:
            m_state = STATE_7;
            FeSetPrompt(7, g_textBank->strings[0x47], 5, false);
            g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x104, 0xC);
            return;
        case 4:
            g_feFade.m_result = 0x2A;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            return;
        }
    } else if (g_game.input.MenuBack(0)) {
        if (g_widgetMgr.m_w0AC4.m_active)
            g_widgetMgr.m_w0AC4.Release();
        Func_A8330();
    } else if (g_game.input.MenuUp(0) && m_list.pos != 0) {
        m_list.pos--;
    } else if (g_game.input.MenuDown(0) && m_list.pos + 1 < m_list.count) {
        m_list.pos++;
    } else if (g_game.input.MenuPressed10(0)) {
        g_feFade.m_result = 0x24;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000a7d50 ?Func_A7D50@COnlineScreen3ABDF4@@
// The text entry was confirmed. State 1: the typed line goes out as a lobby chat message (an empty
// line restores the previous state). State 5: it is sent as a buddy message to the picked name and
// the result prompt is shown; an empty line returns to the menu.
void COnlineScreen3ABDF4::Func_A7D50()
{
    char chat[0x80];
    char text[200];
    if (m_state == STATE_1) {
        const UTF16 *name = g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4);
        if (WStrLen(name) > 0) {
            UnicodeToUtf8(name, chat, 0x80);
            g_netSession.m_lobby.SendChat(chat);
        } else {
            RestoreState();
        }
    } else if (m_state == STATE_5) {
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        const UTF16 *name = g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4);
        if (WStrLen(name) > 0) {
            UnicodeToUtf8(name, text, 200);
            m_state = STATE_6;
            g_buddyClient.m_110Done = OnlineShowPrompt;
            g_buddyClient.m_110User = this;
            int error = BuddyTranslateError(BuddyApiSendText(g_buddyClient.m_ref, m_name, text,
                                                             BuddyErrorCallback, &g_buddyClient));
            if (error == 0) {
                g_widgetMgr.m_w4BF0.Func_BC490(text);
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(0, g_textBank->strings[0x2C], 0xF, false);
            } else {
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(2, g_textBank->strings[0xBA], 0, false);
            }
        } else {
            ResetMenu();
        }
    }
}

// FUNCTION: 0x000a7f50 ?RestoreState@COnlineScreen3ABDF4@@
// Leaves a pop-up state (1 or 5) for the state saved in m_45c and sets that state up again.
void COnlineScreen3ABDF4::RestoreState()
{
    if (m_state == STATE_1 || m_state == STATE_5) {
        m_state = m_45c;
        ::Func_A8BA0();
        if (m_state == STATE_MENU)
            ResetMenu();
        else if (m_state == STATE_GAMELIST)
            Func_A8330();
        else if (m_state == STATE_3)
            Func_A84A0();
    }
}

// FUNCTION: 0x000a7fa0 ?LeaveState@COnlineScreen3ABDF4@@
void COnlineScreen3ABDF4::LeaveState()
{
    char s = m_state;
    if (s == STATE_1)
        return;
    if (s != STATE_MENU) {
        if (s == STATE_GAMELIST) {
            CloseEntryWidgets();
            Func_A80F0();
            return;
        }
        if (s != STATE_3)
            goto done;
    }
    CloseMenuWidget();
done:
    Func_A80F0();
}

static __forceinline void SetMenuItem(CMenuItem *item, const unsigned short *text, bool enabled)
{
    item->text = text;
    item->enabled = enabled;
    item->highlight = false;
}

// FUNCTION: 0x000a7ff0 ?ResetMenu@COnlineScreen3ABDF4@@ (MATCH with the SetMenuItem __forceinline helper, ddcb4)
// Back to the four-entry main menu (this EDI); leaves any lobby game still open.
void COnlineScreen3ABDF4::ResetMenu()
{
    CONV_ALIGN_NEED();      // W in the game: PollLeavePrompt 0xA8E60 pads for it (esc97)
    m_state = STATE_MENU;
    SetMenuItem(&m_items[0], g_textBank->strings[0x417], false);
    SetMenuItem(&m_items[1], g_textBank->strings[0x416], false);
    SetMenuItem(&m_items[2], g_textBank->strings[0x399], false);
    SetMenuItem(&m_items[3], g_textBank->strings[0x418], false);
    CFeListPos *menuList = &m_list;
    menuList->pos = 0;
    menuList->count = 4;
    CloseMenuWidget();
    g_widgetMgr.m_w0AC4.Setup(krMenuIndent, 240.0f, krMenuGapX, krMenuGapY, menuList, m_items, false, krItemExtentX, false);
    g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 3);
    if (g_fe_57BD1C) {
        m_state = STATE_WAITING;
        g_netSession.Func_1B7CC0();
        g_netSession.m_lobby.LeaveGame();
    }
}

extern CVec2 g_fe_406C60;               // 0x00406C60 (placeholder names: the help box layout, 0xA80F0)
extern SVec2Init g_fe_406C68Data;  // 0x00406C68
#define g_fe_406C68 ((CVec2 &)g_fe_406C68Data)
extern SVec2Init g_fe_406C70Data;  // 0x00406C70
#define g_fe_406C70 ((CVec2 &)g_fe_406C70Data)
extern SVec2Init g_fe_406C78Data;  // 0x00406C78
#define g_fe_406C78 ((CVec2 &)g_fe_406C78Data)

// FUNCTION: 0x000a80f0 ?Func_A80F0@COnlineScreen3ABDF4@@QAEXXZ
// Enters state 1 (remembering the old state in m_45c): closes the arrows widget and builds the
// framed help text box with the prompt hint (this EAX). The box is laid out like Func_A8BA0's.
void COnlineScreen3ABDF4::Func_A80F0()
{
    m_45c = m_state;
    m_state = STATE_1;
    CloseMenuWidget();
    g_widgetMgr.m_w0F40.Func_CDDD0(true, 0);
    g_widgetMgr.m_w0F40.m_3208 = 0x27E;
    g_widgetMgr.m_w0F40.Func_CED80B(g_widgetMgr.m_w0F40.m_19 ^ g_widgetMgr.m_w0F40.m_18,    // b3x: m_19 first (0xA812B)
                                    g_widgetMgr.m_w0F40.m_1A, g_widgetMgr.m_w0F40.m_1B);
    g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x40000144, 0xF);
    CB3ChatDisplayComponent &w = g_widgetMgr.m_w4160;
    w.Raw<CVec2>(0x840) = g_fe_406C60;
    w.Raw<CVec2>(0x848) = g_fe_406C68;
    w.Raw<CVec2>(0x850) = g_fe_406C70;
    w.Raw<CVec2>(0x858) = g_fe_406C78;
    w.Raw<CVec2>(0x10) = g_fe_406C78;
    w.Raw<float>(0xA8) = 16.0f;
    {
        CVec2 anchor(w.Raw<float>(0x840), w.Raw<float>(0x844) - 1.0f);
        w.m_860->SetupAnchoredRect(&w.Raw<CVec2>(0x10), &anchor, &g_feFade.m_black, &w.Raw<CVec2>(0x848), &w.Raw<CVec2>(0x858));
    }
    CVec2 off = w.Raw<CVec2>(0x840) - w.Raw<CVec2>(0x850) * w.Raw<CVec2>(0x848);
    off.y += 2.0f;
    w.m_root->pos = off;
    w.m_root->size = CVec2(w.Raw<float>(0x850), w.Raw<float>(0x854));
    ((CFeSpriteSetup *)w.m_864)->SetupPanelEx(&w.Raw<CVec2>(0x840), &w.Raw<CVec2>(0x848),
                                              &w.Raw<CVec2>(0x850), 0x1D, 0);
    w.Func_C21F0(9);
}

// Layout data of the game list (pairs of floats in .data 0x405870..0x405880).

// FUNCTION: 0x000a8330 ?Func_A8330@COnlineScreen3ABDF4@@QAEXXZ
// (esc139: the old residual, mov eax,size before lea ecx,pivot, was SetupAnchoredRect's declaration
// order; it matches with the (pivot, size) declaration, R9.)
// Opens the game list (state 2): a framed text box with a background panel, the scroll bar and
// the page hint, and clears the nine row styles to the fade colour (this EDI).
void COnlineScreen3ABDF4::Func_A8330()
{
    CVec2 zero(0.0f, 0.0f);
    m_state = STATE_GAMELIST;
    m_scroll = 0;
    CB3TableComponent &box = g_widgetMgr.m_w49D0;
    int root = g_feFade.m_texDict.m_textureId;
    box.m_active = true;
    box.m_0B = false;
    box.m_flags = 1;
    box.Raw<int>(0x1C) = 0;
    CFeSpriteDef *text = g_feFade.m_texDict.Alloc(root, box.m_layer + 1);
    box.m_0c = text;
    text->SetupAnchoredRect(m_pad58, &kListAnchor, &g_feFade.m_black, &zero, &kListSize);
    if (box.m_flags & 1) {
        CFeSpriteSetup *back = (CFeSpriteSetup *)g_feFade.m_texDict.Alloc(root, box.m_layer);
        box.m_10 = (int)back;
        if (box.m_flags & 2)
            back->SetupPanelEx(&kListAnchor, &zero, &((CFeSpriteDef *)box.m_0c)->size, 0x1F, 0);
        else
            back->SetupPanelEx(&kListAnchor, &zero, &kListSize, 0x1F, 0);
    }
    m_gameList.pos = 0;
    CFeListPos *gameList = &m_gameList;
    gameList->count = 9;
    C_vt_003AB590 &bar = g_widgetMgr.m_w4A10;
    bar.Raw<CFeListPos *>(0x0C) = gameList;
    bar.m_active = true;
    bar.m_0B = false;
    bar.Raw<int>(0x18) = -1;
    bar.Raw<int>(0x1C) = 0;
    bar.Raw<void *>(0x10) = box.m_0c;
    CFeListPos *scrollList = (CFeListPos *)&m_24;
    scrollList->pos = 0;
    scrollList->count = 9;
    g_widgetMgr.m_w6078.Init(&kScrollBarAnchorValue, &kListPivot, scrollList, krScrollBoxHeight);
    g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 3);
    CVec4 *style = &Style(0);
    int n = 9;
    do {
        *style = *(CVec4 *)&g_feFade;
        style = (CVec4 *)((char *)style + 0x50);
    } while (--n);
}

// FUNCTION: 0x000a84a0 ?Func_A84A0@COnlineScreen3ABDF4@@QAEXXZ
// State 3: rebuilds the buddy-name menu for the picked name. The roster entry's pending / online /
// invited / blocked flags choose which of the five rows are greyed out (this EDI).
void COnlineScreen3ABDF4::Func_A84A0()
{
    CONV_ALIGN_NEED();
    BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    bool pending;
    if (!entry)
        pending = false;
    else
        pending = BuddyRosterIsFriend(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    bool online;
    if (!entry)
        online = false;
    else
        online = BuddyRosterIsMuted(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    bool invited;
    if (!entry)
        invited = false;
    else
        invited = BuddyRosterAskedUs(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    bool blocked;
    if (!entry)
        blocked = false;
    else
        blocked = BuddyRosterIsAsked(entry) == 1;
    bool plain = !pending && !invited && !blocked;
    CFeListPos *menuList;
    if (m_464 == m_gameList.pos) {
        menuList = &m_list;
        SetMenuItem(&m_items[0], g_textBank->strings[0x4f], false);
        menuList->count = 1;
    } else {
        SetMenuItem(&m_items[0], g_textBank->strings[0x4e], !(plain && g_buddyClient.m_connected));
        SetMenuItem(&m_items[1], g_textBank->strings[0x1c], !(pending && g_buddyClient.m_connected));
        SetMenuItem(&m_items[2], g_textBank->strings[0x4f], false);
        SetMenuItem(&m_items[3], g_textBank->strings[0x1f], online || !g_buddyClient.m_connected);
        SetMenuItem(&m_items[4], g_textBank->strings[0x42b], false);
        menuList = &m_list;
        menuList->count = 5;
    }
    menuList->pos = 0;
    CloseMenuWidget();
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, menuList, m_items, false, krItemExtentX, false);
    m_state = STATE_3;
    g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 3);
}

// The menu's row table: 9 cell styles of 0x50 bytes from +0x160 (colour at +0x20), a table of 9
// {fit, text, style} callbacks at +0xF0 and two column tables ({a, b, flag}) at +0x78 and +0xE4.
struct CFeStyledCell;
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const struct CFeIconXform *xf, CFeStyledCell *cell);  // 0x001C3750 (render2d_005.cpp)
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                                                                      // 0x001C4750
struct SMenuCol { float a, b; bool flag; };                 // 0xC
struct SMenuCellFns { void *fit; void *text; void *style; };   // 0xC
struct SMenuStyle                                           // 0x50
{
    char            m_00[0x20];
    CVec4           colour;                                 // +0x20
    CVec2           pos;                                    // +0x30
    char            m_38[8];
    float           size;                                   // +0x40
    CFont          *font;                                   // +0x44
    unsigned short *text;                                   // +0x48
    int             m_4c;
};

// FUNCTION: 0x000a86d0 ?Func_A86D0@COnlineScreen3ABDF4@@QAEXXZ
// i4o 75 -> MATCH: the nine records are one `for` loop that VC unrolls (written out by a macro, rows 3-8 stored `style`
// first), m_4c before text, and the header stores in an order found by an order search.
// (older notes; w56b (not changed, 75): rows 0-2 of the unrolled records already agree with the game; rows 3-8 emit the cell-fn `style` store (+0x11c, +0x14c ..) first where the game stores m_4c, fit, text, style, and the head loads m_454 into ECX with the two CVec2 temp words in EDX/ECX where the game pushes ESI first and uses it for all three; frame 0x14 vs 8, the 9 unrolled style/callback records are interleaved differently (game: colour copy, floats via [esp+8]/[esp+0xc] temps, table words in between) and the column tables are written in another order; behaviour is the same; esc128: every table addressed from `this` (no cols/extra/fns/styles pointer locals) gives this=EAX as in the game (was EDX, which cost the caller 0xA6EE0 its MATCH) and 483 -> 407; pointer locals for cols/extra/fns only: 480)
// Fills the menu's row styles: every row gets the normal colour, the small font and its text slot; the
// column tables start at 8 / 26 (and 216 for the extra column).
void COnlineScreen3ABDF4::Func_A86D0()
{
    RawAt<SMenuCol *>(this, 0x68) = &RawAt<SMenuCol>(this, 0x78);
    RawAt<int>(this, 0x60) = 9;
    RawAt<SMenuCol *>(this, 0x6C) = &RawAt<SMenuCol>(this, 0xE4);
    RawAt<unsigned short *>(this, 0x74) = m_454;
    RawAt<CVec2>(this, 0x58) = CVec2(-1.0f, -1.0f);
    RawAt<int>(this, 0x64) = 1;
    RawAt<SMenuCellFns *>(this, 0x70) = &RawAt<SMenuCellFns>(this, 0xF0);
    RawAt<SMenuCol>(this, 0xE4).a = krListIndent;
    RawAt<SMenuCol>(this, 0xE4).b = 216.0f;
    RawAt<SMenuCol>(this, 0xE4).flag = false;
    RawAt<SMenuCol>(this, 0x78).a = krListIndent;
    RawAt<SMenuCol>(this, 0x78).b = 26.0f;
    RawAt<SMenuCol>(this, 0x78).flag = false;
    int i;
    for (i = 1; i < 9; i++) {
        (&RawAt<SMenuCol>(this, 0x78))[i].a = 0.0f;
        (&RawAt<SMenuCol>(this, 0x78))[i].b = 26.0f;
        (&RawAt<SMenuCol>(this, 0x78))[i].flag = false;
    }
    for (i = 0; i < 9; i++) {
        (&RawAt<SMenuStyle>(this, 0x160))[i].colour = g_feFade.colour;
        (&RawAt<SMenuStyle>(this, 0x160))[i].size = 26.0f;
        (&RawAt<SMenuStyle>(this, 0x160))[i].font = g_graphicsManager.m_fontSmall;
        (&RawAt<SMenuStyle>(this, 0x160))[i].m_4c = 0;
        (&RawAt<SMenuStyle>(this, 0x160))[i].text = m_rows[i];
        (&RawAt<SMenuStyle>(this, 0x160))[i].pos = CVec2(0.0f, 0.5f);
        (&RawAt<SMenuCellFns>(this, 0xF0))[i].fit = (void *)DrawFeCellFitB;
        (&RawAt<SMenuCellFns>(this, 0xF0))[i].text = (void *)(void (*)(CVec2 *, int, CFeStyledCell *))FeDrawCellText;
        (&RawAt<SMenuCellFns>(this, 0xF0))[i].style = &(&RawAt<SMenuStyle>(this, 0x160))[i];
    }
}

// FUNCTION: 0x000a8b80 ?CloseMenuWidget@@YAXXZ
// Closes the menu widget (g_widgetMgr+0xAC4) if it is open. Inlined in most callers; this is the
// out-of-line copy (a tail jump to the widget's Release).
inline void CloseMenuWidget()
{
    if (g_widgetMgr.m_w0AC4.m_active)
        g_widgetMgr.m_w0AC4.Release();
}

// Layout of the prompt help box (placeholder names; .data 0x406C80, 0x406C88, 0x4A3270).
extern CVec2 g_fe_406C80;
extern CVec2 g_fe_406C88;
extern CVec2 g_fe_4A3270;

// FUNCTION: 0x000a8ba0 (MATCH: spritePos local, y += 2, root loaded into a local, then the pos store; ddcb4)
// Sets up the help text box after a pop-up state (called from RestoreState): hides the prompt
// widget, copies the layout into the text widget g_widgetMgr+0x4160 and builds its frame sprites.
void Func_A8BA0()
{
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    CB3ChatDisplayComponent &w = g_widgetMgr.m_w4160;
    w.Raw<CVec2>(0x840) = g_fe_406C80;
    w.Raw<CVec2>(0x848) = g_fe_4A3270;
    w.Raw<CVec2>(0x858) = w.Raw<CVec2>(0x850) = g_fe_406C88;
    w.Raw<CVec2>(0x10) = g_fe_406C88;
    w.Raw<float>(0xA8) = 9.0f;
    {
        CVec2 anchor(w.Raw<float>(0x840), w.Raw<float>(0x844) - 1.0f);
        w.m_860->SetupAnchoredRect(&w.Raw<CVec2>(0x10), &anchor, &g_feFade.m_black, &w.Raw<CVec2>(0x848), &w.Raw<CVec2>(0x858));
    }
    CVec2 spritePos = w.Raw<CVec2>(0x840) - w.Raw<CVec2>(0x850) * w.Raw<CVec2>(0x848);
    spritePos.y += 2.0f;
    CFeSpriteDef *root = w.m_root;
    root->pos = spritePos;
    w.m_root->size = CVec2(w.Raw<float>(0x850), w.Raw<float>(0x854));
    ((CFeSpriteSetup *)w.m_864)->SetupPanelEx(&w.Raw<CVec2>(0x840), &w.Raw<CVec2>(0x848), &w.Raw<CVec2>(0x850), 0x1E, 0);
    w.Func_C21F0(9);
}

// FUNCTION: 0x000a8d70 ?CloseEntryWidgets@@YAXXZ
void CloseEntryWidgets()
{
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Release();
    if (g_widgetMgr.m_w4A10.m_active) {
        g_widgetMgr.m_w4A10.m_active = false;
        if (g_widgetMgr.m_w4A10.Raw<void *>(0x14)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_w4A10.m_layer, g_widgetMgr.m_w4A10.Raw<void *>(0x14));
            g_widgetMgr.m_w4A10.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_w6078.m_active)
        g_widgetMgr.m_w6078.Release();
}

// FUNCTION: 0x000a8dd0 ?OnlineMenuRowCallback@@
bool OnlineMenuRowCallback(const char *name, int a1, bool first, int a3, int a4, int a5, int a6,
                           int a7, COnlineScreen3ABDF4 *menu)
{
    Utf8ToUnicode(name, menu->m_rows[menu->m_468], 0x20);
    if (first)
        menu->m_464 = menu->m_468;
    menu->Style(menu->m_468) = g_feFade.colour;
    menu->m_468++;
    return true;
}

// FUNCTION: 0x000a8e40
// Enumeration callback (0x1BB4B0, user = the menu): keeps the name of the entry.
bool OnlineMenuNameCallback(const char *name, int a1, int a2, int a3, int a4, int a5, int a6,
                            int a7, COnlineScreen3ABDF4 *menu)
{
    strncpy(menu->m_name, name, sizeof(menu->m_name));
    return true;
}

// FUNCTION: 0x000a8e60 ?PollLeavePrompt@COnlineScreen3ABDF4@@
void COnlineScreen3ABDF4::PollLeavePrompt()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        CloseMenuWidget();
        ResetMenu();
    }
}

// FUNCTION: 0x000a8ea0 ?PollLobbyRequest@COnlineScreen3ABDF4@@ (MATCH with the Play tail written in each case, ddcb4)
// State 8 (waiting for the lobby while leaving): any answer backs out of the screen.
void COnlineScreen3ABDF4::PollLobbyRequest()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (lobby->GetRequestStatus()) {
    case LOBBYREQ_DONE:
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        if (g_sfx.m_backStarted)
            return;
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        return;
    case LOBBYREQ_FAILED:
        lobby->m_failed = false;
        lobby->m_busy = false;
        lobby->m_aborted = true;
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        if (g_sfx.m_backStarted)
            return;
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        return;
    default:
        return;
    }
}
void OnlinePromptCallbackB(char flag, void *user);

// FUNCTION: 0x000a8f80 ?Func_A8F80@COnlineScreen3ABDF4@@QAEXXZ
// State 7: the "add buddy" prompt was answered. Accept (4) sends the request for the picked name
// and shows the matching result prompt; 5 goes back to state 3; 0 (cancel) leaves for the main menu.
void COnlineScreen3ABDF4::Func_A8F80()
{
    int answer = g_widgetMgr.m_w0E70.Poll(0, true);
    if (answer == 4) {
        g_buddyClient.m_F0Done = (BuddyDoneT)OnlinePromptCallbackB;
        g_buddyClient.m_F0User = this;
        int error = BuddyTranslateError(
            BuddyApiMute(g_buddyClient.m_ref, m_name, BuddyF0Callback, &g_buddyClient));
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
            g_widgetMgr.m_w0D80.Release();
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
            g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(4, 3);
        }
    } else if (answer == 5) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        m_state = STATE_3;
    } else if (answer == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        CloseMenuWidget();
        ResetMenu();
    }
}

// FUNCTION: 0x000a9120 ?Func_A9120@COnlineScreen3ABDF4@@QAEXXZ
// (esc253, from ddc: back arm inside the pad loop and an if/else-if chain for the rest; the previous body had
// lost the back arm's code entirely.)
// State 5 (the page list is shown): navigation of the 0xF40 widget by the pads and the menu buttons;
// back (any pad's sixth repeat) returns to the main menu.
void COnlineScreen3ABDF4::Func_A9120()
{
    CONV_STACK_THIS();
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_w0F40;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[6].pressed) {
            g_sfx.Play(g_sfx.m_channelB, 0x87F985B778000000ui64, 0.3f, 1.0f, false, 0.0f);
            w.Func_CDDD0(false, 0);
            CloseMenuWidget();
            Func_A84A0();
            return;
        }
    }
    if (g_game.input.MenuLeft(0)) {
        w.Func_CE080();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuRight(0)) {
        w.Func_CE140();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuUp(0)) {
        w.Func_CE200();
        g_sfx.PlayKbMove();
    } else if (g_game.input.MenuDown(0)) {
        w.Func_CE250();
        g_sfx.PlayKbMove();
    } else if (g_game.input.MenuAccept(0)) {
        w.Func_CF2E0(w.m_page);
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressed12(0)) {
        w.Func_CDF80();
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressed13(0)) {
        w.SelectPage2();
        g_sfx.PlayKbSelect();
    } else {
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[14].pressed != 0;
            if (pressed) {
                w.SelectPage3();
                g_sfx.PlayKbSelect();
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
    }
}

// FUNCTION: 0x000a93b0 ?PollPrompt6@COnlineScreen3ABDF4@@
void COnlineScreen3ABDF4::PollPrompt6()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        Func_A84A0();
        PlayFeStartSound();
    }
}

// FUNCTION: 0x000a9420 ?OnlinePromptCallbackA@@YAXDPAX@Z
void OnlinePromptCallbackA(char flag, void *user)
{
    if (flag) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x52], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x53], 0, false);
    }
    g_widgetMgr.m_w0D80.Func_D4700(4, 3);
}

// FUNCTION: 0x000a94c0 ?OnlinePromptCallbackB@@YAXDPAX@Z
void OnlinePromptCallbackB(char flag, void *user)
{
    if (flag) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x49], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x4a], 0, false);
    }
    g_widgetMgr.m_w0D80.Func_D4700(4, 3);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
SVec2Init g_fe_406C68Data = { 0.0f, 1.0f };              // 0x00406C68
SVec2Init g_fe_406C70Data = { 560.0f, 96.0f };           // 0x00406C70
SVec2Init g_fe_406C78Data = { 560.0f, 240.0f };          // 0x00406C78
// ==== end of data ====
