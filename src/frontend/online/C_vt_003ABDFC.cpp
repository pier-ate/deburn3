// Online menu screen C_vt_003ABDFC (g_screenMgr+0x4BC0) (config/tu_split.csv tu 262,
// 0xA63D0-0xA6694; no .CRT$XCU segment). Its activation (0xA6140) is online_003.cpp.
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 261 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants261(float r) { return r * krPopupWidth; }
#include "frontend/online/onlinescreens.h"
#include "net/netsession_min.h"
#include "cg1/unicode.h"

// ---- online_003.cpp until q2x (tools/filemerge.py) ----
// The list record's position and count, as ints (the inline setter of the other online screens).
static __forceinline void SetListPos(CFeListPos *list, int pos, int count)
{
    list->pos = pos;
    list->count = count;
}

static __forceinline void SetItem(CMenuItem *item, const unsigned short *text, bool enabled)
{
    item->text = text;
    item->enabled = enabled;
    item->highlight = false;
}

// FUNCTION: 0x000a6140 ?Activate@COnlineScreen3ABDFC@@ (MATCH i9o, 2 -> 0: every item through SetItem, no `items`
// local. Older: w54b 7 -> 2: `CMenuItem *items = m_items;` is now the FIRST statement (before SetCurrentScreen): list EAX / items ECX now as the game; declared after the list stores, before item 0, before Show/Open/Refresh it stays 7 / 7 / 61 / 153, and item 0 written through `items[0]` or a reference 151 (items moves to EBX); list and items both at the top (either order of the list) 2 / items-first 15; left one row: item 0's text-bank chain loads `mov ecx,[g_game]; mov edx,[ecx+0xc]` where the game uses EDX for both (a scratch value takes ECX before it in the game); older: only scheduling in the item block: the game computes `lea ecx,&m_items` after the item-1 text load (ours after item 0) and stores item 4's two flag bytes before the g_fe_57C390 compare (ours after); esc160: the late pushes were the alignment mode (ONL_SETUP_F0EA0_NEED: Setup is W; the driver calls Activate from a provider, as the game's aligned flow states do): 85 -> 29; count-1 read through this, stored through list: 29 -> 15; esc168: a named `CMenuItem *items = m_items` after item 0 (C_vt_003ABDEC's form) used for item 1 and the Setup argument: 15 -> 14 (lea of the items now after item 1 like the game); left: list/items swap EAX/ECX and the g_fe_57C390 compare is scheduled before item 4's flag stores; tried: copy after item 1 (24), at the top for every item (43), raw `(char *)this + 8` (14), `items` declared first (14), `&m_list` in Setup (14), list re-assigned after item 1 (14), item 4 through items (25); esc286: the driver escapes &g_fe_57C390 (RULES 2026-11-01 (2)), so its compare follows item 4's stores like the game: 14 -> 7; left only list/items in EAX/ECX swapped (game list EAX, items ECX); `items` declared at the top and assigned after item 0: same 7; esc300 retried esc168's forms after the escape fix: no list local / `&m_list` in Setup 20, m_items in Setup 20, list taken after the pos store 7; esc576: else-arm count via list (20) / ushort local (16) / no local (18) / `m_list.pos = 0` (16) / `list->count--` (20), Setup through a local-class forceinline helper with reordered params (65: not expanded), escprune (the one entry is load-bearing: 7 -> 14 without it), permuter 600 s mix (7); esc578: the esc561 lever on Setup (CL flag declared before list, between list and items,
// after items; every call site and stand-in swapped together): 7 in all three, no MATCH change in the 27 Setup TUs,
// reverted (list/items are long-lived locals here, not argument temporaries); best score 7)
// f38t (2, unchanged): three effects mapped. (a) `items` declared at the top: list EAX / items ECX as the game, but
// item 0's text chain takes ECX; declared just before item 0 the chain is EDX, EDX like the game. (b) The `lea ecx,
// [ebp+8]` lands after the text load of the item FOLLOWING the last item written through `items` (game: after item
// 2's load, so item 1 is the last). (c) Declared before item 0 and used for item 1, list and items swap EAX/ECX.
// Forms: before item 0, item 0 only through items 8 (registers and chain right, lea one item early); items 0 + 1
// through items 7 (swap only), with list at the top 7, items declared before list 7, + the else-arm count through
// list 20; item 0 + item 1's text only 14; at the top with item 0 only 10; at the top with items 0 + 1 151.
// Called (this on the stack) by the online flow states 0x6E90A, 0x6EA8D and 0x6EAE1. Logs the
// buddy client in with the default persona and leaves any lobby game still open.
bool COnlineScreen3ABDFC::Activate()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_w0A98.SetText(0xe, g_textBank->strings[0x8F]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x1000144, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w5D60.Show();

    SetListPos(&m_list, 0, 6);
    SetItem(&m_items[0], g_textBank->strings[0xC46], false);
    SetItem(&m_items[1], g_textBank->strings[0xC45], false);
    SetItem(&m_items[2], g_textBank->strings[0x6C], false);
    SetItem(&m_items[3], g_textBank->strings[0x6E], false);
    SetItem(&m_items[4], g_textBank->strings[0x6D], false);
    if (g_fe_57C390 > 0)
        SetItem(&m_items[5], g_textBank->strings[0x2AF], false);
    else
        SetListPos(&m_list, 0, m_list.count - 1);
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_list, m_items, false, kScreenWidth, false);

    char user[104];
    char password[104];
    UnicodeToUtf8(g_textBank->strings[0x16], user, 100);
    UnicodeToUtf8(g_textBank->strings[0xBF3], password, 100);
    FeBuddySetLogin(&g_buddyClient, user, password, g_onlineLocales[g_language]);
    FeBuddyLogin(&g_buddyClient);

    if (g_fe_57BD1C) {
        m_state = 0;
        g_netSession.Func_1B7CC0();
        g_netSession.m_lobby.LeaveGame();
    } else {
        m_state = 1;
    }
    return true;
}
// ---- end of it ----

// FUNCTION: 0x000a63d0 ?Slot0@COnlineScreen3ABDFC@@
void COnlineScreen3ABDFC::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;

    switch (m_state) {
    case 0:
        switch (g_netSession.m_lobby.GetRequestStatus()) {
        case LOBBYREQ_FAILED:
            g_netSession.m_lobby.m_failed = false;
            g_netSession.m_lobby.m_busy = false;
            g_netSession.m_lobby.m_aborted = true;
            // fall through
        case LOBBYREQ_DONE:
            g_netSession.Func_1B7CC0();
            m_state = 1;
            break;
        }
        break;
    case 1:
        break;
    case 2:
        PollLeavePrompt();
        return;
    default:
        return;
    }

    if (g_game.input.MenuAccept(0) && g_netSession.m_lobby.GetRequestStatus() != LOBBYREQ_PENDING) {
        g_feFade.m_result = 1;
        g_feFade.m_pad = g_game.input.m_b38;
    } else if (g_game.input.MenuBack(0) && g_netSession.m_lobby.GetRequestStatus() != LOBBYREQ_PENDING) {
        m_state = 2;
        FeSetPrompt(7, g_textBank->strings[0x83], 5, false);
        return;
    } else if (g_game.input.MenuPressed10(0) && g_netSession.m_lobby.GetRequestStatus() != LOBBYREQ_PENDING) {
        g_feFade.m_result = 0x24;
    } else {
        if (g_game.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_game.input.MenuDown(0))
            m_list.Next();
        return;
    }
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = 3;
    PlayFeStartSound();
}

// FUNCTION: 0x000a65b0 ?PollLeavePrompt@COnlineScreen3ABDFC@@
// The "leave?" prompt: 4 leaves the online session, 5 dismisses the prompt.
bool COnlineScreen3ABDFC::PollLeavePrompt()
{
    int result = g_widgetMgr.m_w0E70.Poll(0, true);
    if (result == 4) {
        g_fe_5A375A = false;
        g_netSession.Func_FC9F0();
        g_menuFlow.m_state630.m_80 = false;
        g_menuFlow.m_state630.m_82 = false;
        OnlineScreenBack(3);
    } else if (result == 5) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        m_state = 1;
    }
    return true;
}
