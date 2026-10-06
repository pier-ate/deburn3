// Online list screen C_vt_003AC08C (config/tu_split.csv tu 259, 0xA4900-0xA52F0, .CRT$XCU segment
// 246: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/screens_C_vt_003AC08C.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "net/netsession_min.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "frontend/screenmgr.h"
#include "frontend/online/screens_C_vt_003ABF04.h"     // g_feTextHeap
#include "frontend/C_vt_003AB4C0.h"
#include "cg1/lobbyclient.h"
#include "audio/sfxplayer.h"
#include <string.h>

extern CFeHelpText g_fe_46889C;         // 0x0046889C

// FUNCTION: 0x000a4900 ?Activate@COnlineScreen3AC08C@@ (NONMATCHING only store scheduling in the id==-1 arm: the game stores help.list.pos after `push 1` and the text pointer in EAX before `push list`/`mov ebx,help`, and the m_state/m_count/pos/last stores before the ListBuddies argument pushes; ours reorders both; tried: pos/text/count store orders, text local, cell loop as indexed/pointer walk (pointer walk matches))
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
        unsigned short *row = g_feTextHeap;
        g_feTextHeap += 0x10;
        *rows++ = row;
        items->text = row;
        items->enabled = false;
        items++;
    }
    unsigned short *text0 = g_feTextHeap;
    g_feTextHeap += 0x20;
    m_text = text0;
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x6C]);
    g_widgetMgr.m_w0000.Open(0);
    if (a == -1) {
        g_fe_46889C.text = g_textBank->strings[0x6F];
        g_fe_46889C.list.pos = 0;
        g_fe_46889C.list.count = 1;
        g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 1);
        g_widgetMgr.m_w0A7C.Refresh();
        g_widgetMgr.m_w5D60.Show();
        g_widgetMgr.m_w0D80.Func_D4700(0x145, 0, 3);
        m_state = 1;
        m_count = 0;
        m_pos = 0;
        m_last = 1;
        m_filled = 0;
        m_timer = 0;
        g_netSession.m_lobby.ListBuddies(OnlineListEntryCb, this);
        g_widgetMgr.m_w0C8C.Setup((CFeListPos *)&m_pos, (CMenuItem *)m_cells);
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

// FUNCTION: 0x000a4bc0 ?OnlineListEntryCb@@YA_NHPBDHH_NPAX@Z (NONMATCHING the game has a dead `push ecx`/`pop ecx` pad (aligned mode) and reads m_filled back for m_count after the m_last store (m_last from the register); ours has no pad; tried: ALIGN_NEED in the Utf8ToUnicode stand-in, CFeListPos view of m_pos/m_last)
// ListBuddies callback: appends one entry; stops (false) when the list is full.
bool OnlineListEntryCb(int id, const char *name, int a, int b, bool last, void *ctx)
{
    COnlineScreen3AC08C *s = (COnlineScreen3AC08C *)ctx;
    s->m_entries[s->m_filled].id = id;
    strncpy(s->m_entries[s->m_filled].name, name, 0x21);
    s->m_entries[s->m_filled].a = a;
    s->m_entries[s->m_filled].b = b;
    Utf8ToUnicode(name, s->m_rows[s->m_filled], 0x10);
    s->m_filled++;
    if (s->m_filled > s->m_count) {
        s->m_pos = 0;
        s->m_last = (unsigned short)s->m_filled;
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
    out = WStrNCat(out, g_textBank->strings[0x390], 0x20);
    value = m_entries[m_pos].b;
    if (value < 0) {
        value = -value;
        *out++ = minus;
    }
    IntToWStr(out, value, 1, 0);
    g_widgetMgr.m_w0D08.SetText(m_text, 0, 0, 80.0f);
}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
extern float g_fe_56ED58;
float g_fe_56ED58;                                       // 0x0056ed58
extern float g_fe_56ECCC;
float g_fe_56ECCC;                                       // 0x0056eccc
extern CVec2 g_fe_56ECD8;
CVec2 g_fe_56ECD8;                                       // 0x0056ecd8
// ==== end datadefs ====
