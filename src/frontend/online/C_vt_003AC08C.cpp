// Online list screen C_vt_003AC08C (config/tu_split.csv tu 259, 0xA4900-0xA52F0, .CRT$XCU segment
// 246: headers H1 H2 H3 H5 H4 H6).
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
#include "core/inobject.h"
#include "frontend/online/screens_C_vt_003AC08C.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "net/netsession_min.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "frontend/screenmgr.h"
#include "frontend/online/screens_C_vt_003ABF04.h"     // g_feFade.m_strings.m_next
#include "frontend/C_vt_003AB4C0.h"
#include "cg1/lobbyclient.h"
#include "audio/sfxplayer.h"
#include "frontend/online/onlinefe.h"
#include "frontend/fecommon.h"
#include "frontend/felist.h"
#include "game/raceobj.h"
#include <string.h>

// The file's own constants, in the game's order (row 259 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krBoxMidX = krMenuPageCentreX;                              // 0x0056EC3C 320
const float krWaitBoxOriginY = krLayoutCentreY;                         // 0x0056EC18 240
const float krInviteBoxWidth = 610.0f - krBoxMidX;                      // 0x0056EC1C 290
const float krRoomTextOffsetY = 275.0f - krWaitBoxOriginY;              // 0x0056EC94 35

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants259(float r) { return r * krPopupWidth; }

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// FUNCTION: 0x000a4900 ?Activate@COnlineScreen3AC08C@@
// (esc114: ListBuddies is virtual in the game, so the stand-in is pinned with PIN_METHOD and keeps this=ECX
// (36 -> 27); the help text read into a local before the pos store, the list pointer after the state stores.)
// Makes this the current screen: the row text buffers and title, then either lists the buddies
// (room id -1: the Xbox Live friends), or shows the leave prompt / selects room `a`.
bool COnlineScreen3AC08C::Activate(int a, bool c)
{
    CONV_STACK_THIS();
    SetCurrentScreen(this);
    if (!g_sfx.m_verticalStarted) {
        g_sfx.m_verticalStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
    }
    CMenuItem *items = (CMenuItem *)m_cells;
    unsigned short **rows = m_rows;
    for (int n = 100; n != 0; n--) {
        unsigned short *row = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x10;
        *rows++ = row;
        items->text = row;
        items->enabled = false;
        items++;
    }
    unsigned short *text0 = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x20;
    m_text = text0;
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x6C]);
    g_widgetMgr.m_w0000.Open(0);
    if (a == -1) {
        CFeHelpText *help = &g_fe_46889C;
        const unsigned short *helpText = g_textBank->strings[0x6F];
        help->list.pos = 0;
        help->text = helpText;
        help->list.count = 1;
        g_widgetMgr.m_w0D08.SetHelp(help, krPopupTop, &help->list, 1);
        g_widgetMgr.m_w0A7C.Refresh();
        g_widgetMgr.m_w5D60.Show();
        g_widgetMgr.m_w0D80.Func_D4700(0x145, 3);
        m_state = 1;
        m_count = 0;
        CFeListPos *list = (CFeListPos *)&m_pos;
        list->pos = 0;
        list->count = 1;
        m_filled = 0;
        m_timer = 0;
        g_netSession.m_lobby.ListBuddies(OnlineListEntryCb, this);
        g_widgetMgr.m_w0C8C.Setup(list, (CMenuItem *)m_cells);
        return true;
    }
    m_04 = a;
    if (!c) {
        m_state = 0;
        if (g_fe_57BD1C) {
            g_netSession.Func_1B7CC0();
            g_netSession.m_lobby.LeaveGame();
        }
        const unsigned short *text = g_textBank->strings[0x2F1];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[0].first <= 9)
            button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[0].first]];
        if (g_promptButtons[0].second <= 9)
            button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[0].second]];
        g_widgetMgr.m_w0E70.SetPromptTexts(0, text, button1, button2, 0xF, false);
        return true;
    }
    const unsigned short *text = g_textBank->strings[0x2A];
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[3].first <= 9)
        button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[3].first]];
    if (g_promptButtons[3].second <= 9)
        button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[3].second]];
    g_widgetMgr.m_w0E70.SetPromptTexts(3, text, button1, button2, 1, false);
    m_state = 2;
    m_04 = a;
    g_netSession.m_lobby.SelectRoom(a);
    return true;
}

// FUNCTION: 0x000a4bc0 ?OnlineListEntryCb@@YA_NHPBDHH_NPAX@Z
// esc134: m_pos/m_last are stored through a CFeListPos pointer local; the game then reloads m_filled for m_count
// and the ==100 test (the stores may alias it), which plain member stores do not.
// ListBuddies callback: appends one entry; stops (false) when the list is full.
bool OnlineListEntryCb(int id, const char *name, int a, int b, bool last, void *ctx)
{
    COnlineScreen3AC08C *s = (COnlineScreen3AC08C *)ctx;
    s->m_entries[s->m_filled].id = id;
    strncpy(s->m_entries[s->m_filled].name, name, 0x21);
    s->m_entries[s->m_filled].a = a;
    s->m_entries[s->m_filled].b = b;
    Utf8ToUnicode(name, s->m_rows[s->m_filled], 0x10);
    int n = ++s->m_filled;
    if (n > s->m_count) {
        CFeListPos *l = (CFeListPos *)&s->m_pos;
        l->pos = 0;
        l->count = (unsigned short)n;
        s->m_count = s->m_filled;
    }
    if (s->m_filled == 100) {
        s->m_timer = 0x3C;
        s->RefreshCounts();
        return false;
    }
    if (last) {
        s->m_timer = 0x3C;
        s->RefreshCounts();
    }
    return true;
}

// The lobby failed (or refused) the request: close the prompt bar, clear the lobby flags and show
// the lobby error text of the result count.
static __forceinline void OnlineListLobbyFailed(COnlineScreen3AC08C *s)
{
    s->m_state = 3;
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    g_netSession.m_lobby.m_failed = false;
    g_netSession.m_lobby.m_busy = false;
    g_netSession.m_lobby.m_aborted = true;
    FeSetPrompt(2, g_textBank->strings[g_netSession.ErrorTextId(g_netSession.m_lobby.m_resultCount)], 0, false);
}

// FUNCTION: 0x000a4cb0 ?Slot0@COnlineScreen3AC08C@@ (MATCH i8o, 198 -> 0: CONV_ALIGN_NEED() together with `break` after case 0's failure (all three copies then merge their tails), g_fe_557A6C stored last in case 2. History: w56b: the three failure copies of OnlineListLobbyFailed with `const unsigned short **strings = g_textBank->strings;` first (the game loads the strings pointer before the resultCount read) 198 -> 604 (the constants move: ebx = 3 instead of 0), with CONV_ALIGN_NEED() self 607 (CONV_ALIGN_NEED alone 296: structure 385 vs 384 insns, the case-0 failure copy stays inline instead of jumping to +0x449); ListBuddies stand-in this=ECX is neutral again; the game is a realign8 provider (and esp,-8 + EBP frame, pushes ebx/ebp/esi/edi); no self macro gives no and esp (198), CONV_ALIGN_NEED() self gives the game's prologue but tail moved (296); CONV_ALIGN_OBJ() is dead-stripped (620); the stand-ins SelectRoom and ListBuddies in C_vt_003AC08C.act.cpp now carry ALIGN_NEED() (W callees, alignscan A); the game's case-0 failure block jumps to the tail of the case-2 copy (strings pointer loaded before the resultCount read, so the three prompt copies merge there) while ours reloads strings after ErrorTextId and inlines it; tried: case 0 as break vs return (return matches the sub-eax,ebx chain), strings/bank locals hoisted above the flag stores (worse: constants move to EBX); suspect: provider realign needs more W callee stand-ins (Func_CCC90, Poll, Release, Func_D4700 are shared stand-ins) and the tail merge; best score 198)
// Per-frame update by m_state: 0 waits for the room request, 1 shows the buddy list (up/down,
// accept selects a room, back leaves), 2 waits for the room selection, 3 the failure prompt.
void COnlineScreen3AC08C::Slot0()
{
    CONV_ALIGN_NEED();
    if (g_feFade.m_phase != 5)
        return;
    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (m_state) {
    case 0:
        switch (lobby->GetRequestStatus()) {
        case 0:
            return;
        case 2:
            m_state = 2;
            lobby->CLobbyClient::SelectRoom(m_04);
            return;
        case 1:
            OnlineListLobbyFailed(this);
            break;
        }
        break;
    case 1:
        switch (lobby->GetRequestStatus()) {
        case 2:
            if (m_count == 0) {
                m_state = 3;
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(2, g_textBank->strings[0x74], 0, false);
            }
            break;
        case 1:
            OnlineListLobbyFailed(this);
            break;
        }
        if (g_widgetMgr.m_w0E70.m_active) {
            if (g_widgetMgr.m_w0E70.Poll(0, true) == 1) {
                g_feFade.m_result = 3;
                goto back;
            }
        }
        if (m_count > 0 && g_game.input.MenuAccept(0)) {
            m_04 = m_entries[m_pos].id;
            lobby->CLobbyClient::SelectRoom(m_04);
            m_state = 2;
            g_widgetMgr.m_w0D80.Release();
        } else {
            if (g_game.input.MenuBack(0)) {
                g_feFade.m_result = 3;
                goto back;
            }
            if ((g_game.input.MenuUp(0) && ((CFeListPos *)&m_pos)->Prev())
                || (g_game.input.MenuDown(0) && ((CFeListPos *)&m_pos)->Next())) {
                RefreshCounts();
                return;
            }
            if (g_game.input.MenuPressed10(0)) {
                g_feFade.m_result = 0x24;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 3;
                if (!g_sfx.m_started) {
                    g_sfx.m_started = true;
                    if (g_sfx.m_enabled)
                        g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
                    else
                        g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
                }
                return;
            }
        }
        if (m_timer != 0) {
            m_timer--;
            if (m_timer == 0) {
                m_filled = 0;
                m_timer = 0;
                lobby->CLobbyClient::ListBuddies(OnlineListEntryCb, this);
            }
        }
        break;
    case 2:
        switch (lobby->GetRequestStatus()) {
        case 2:
            g_feFade.m_result = 1;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.m_b38;
            if (!g_sfx.m_started) {
                g_sfx.m_started = true;
                if (g_sfx.m_enabled)
                    g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
                else
                    g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
            }
            break;
        case 1:
            OnlineListLobbyFailed(this);
            break;
        }
        break;
    case 3:
        if (g_game.input.MenuAccept(0)) {
            if (m_count == 0) {
                g_feFade.m_result = 3;
            back:
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = 4;
                if (!g_sfx.m_backStarted) {
                    g_sfx.m_backStarted = true;
                    if (g_sfx.m_enabled)
                        g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
                    else
                        g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
                }
            } else {
                m_state = 1;
                g_widgetMgr.m_w0E70.Func_CCC90();
                g_widgetMgr.m_w0D80.Func_D4700(0x145, 3);
            }
        }
        break;
    }
}

// FUNCTION: 0x000a5250 ?RefreshCounts@COnlineScreen3AC08C@@
// Writes the selected entry's two signed counts, separated by a caption, into the text buffer and
// shows it in the caption widget.
void COnlineScreen3AC08C::RefreshCounts()
{
    unsigned short minus = g_minusSign;
    int value = m_entries[m_pos].a;
    unsigned short *out = m_text;
    if (value < 0) {
        value = -value;
        *out++ = minus;
    }
    out = IntToWStr(out, value, 1, 0);
    out = WStrNCat(out, 0x20, g_textBank->strings[0x390]);
    value = m_entries[m_pos].b;
    if (value < 0) {
        value = -value;
        *out++ = minus;
    }
    IntToWStr(out, value, 1, 0);
    g_widgetMgr.m_w0D08.SetText(m_text, 0, 0, 80.0f);
}
