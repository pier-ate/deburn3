// The online lobby screen C_vt_003ABF94 (config/tu_split.csv tu 247, 0x92160-0x95F10, .CRT$XCU
// segment 236: headers H1 H2 H3 H5 H4 H6 H7).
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
#include "core/consts/highlightfade.h"
#include "frontend/online/screens_C_vt_003ABF94.h"
#include "net/netsession_min.h"
#include "core/conv.h"
#include "frontend/screenmgr.h"
#include "frontend/online/screens_C_vt_003ABF04.h"     // g_feFade.m_strings.m_next
#include "cg1/lobbyclient.h"
#include "cg1/buddyclient.h"
#include "gamemodes/modetext.h"         // FormatWithText, CUtf8Text (0x932B0)

// The file's own constants, in the game's order (row 249 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const CVec2 kScrollBarAnchor(600.0f, 112.0f);                           // 0x00404DF0
const CVec2 kScrollBarPivot(0.5f, 0.0f);                                // 0x00404DF8
const float krBrowseScrollSpanY = krTilePixels * 17.0f;                 // 0x0056E4C0 272

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants249(float r) { return r * krPopupWidth; }
// The roster view of g_buddyClient (cg1/peerjoin.h's CBuddyList, which cannot be included next to buddyclient.h).
class CBuddyList
{
public:
    int GetPresence(const char *name, const char **presence);   // 0x1BE940 (this=ECX, name=EAX)
    int IsJoinable(const char *name, bool *joinable);           // 0x1BE970
};
#include "render/graphicsmgr.h"
#include "core/textbank.h"
#include "frontend/C_vt_003AB5D8.h"     // CFeSprite
#include "frontend/fesprite.h"          // Draw2DImage
#include "frontend/fecommon.h"
#include "net/fesprites.h"              // CFeSpriteSetup
#include "frontend/C_vt_003AB5A8.h"
#include "cg1/unicode.h"
#include "cg1/wstring.h"
#include "frontend/online/screens_C_vt_003ABE14.h"     // OnlineShowPrompt

// FUNCTION: 0x00092160 ?AddEntry@COnlineScreen3ABF94@@
inline void COnlineScreen3ABF94::AddEntry(int textId, int value, bool enabled)
{
    SEntry *entry = &m_entries[m_numEntries];
    entry->text = g_textBank->strings[textId];
    entry->enabled = enabled;
    m_values[m_numEntries] = value;
    m_numEntries++;
}

// The list's scroll bar height. g2: was 0 here; the game's initialiser 0x295D60 loads .rdata 0x3B2070.

extern const char g_lobbyRequestData[];         // 0x003830E0 (screens_C_vt_003ABE74.h)

// FUNCTION: 0x000921a0 ?Activate@COnlineScreen3ABF94@@
// Makes this the current screen: the text buffers, the title widgets and the list, then either
// shows the sign-in-less prompt and connects to the buddy server (when not connected yet) or
// just browses.
bool COnlineScreen3ABF94::Activate()
{
    if (g_feFade.m_screen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFade.m_19fd = false;
    }
    unsigned short *heap = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x300 / 2;
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    *(unsigned short **)((char *)this + 0x138) = heap;
    m_textBase = 0x454;
    void *buf = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x8A8 / 2;
    m_buf158 = buf;
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x1A]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(g_buddyClient.m_state == BUDDYSTATE_6 ? 0x600000105ULL : 0x500000105ULL, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w4BF0.Func_BAB00((int)m_buf158);
    CFeListPos *view = &m_view;
    view->pos = 0;
    view->count = 1;
    g_widgetMgr.m_w6078.Init(&kScrollBarAnchor, &kScrollBarPivot, view, krBrowseScrollSpanY);
    g_widgetMgr.m_w0F40.Func_CD7F0();
    m_state = 2;
    g_widgetMgr.m_w4BF0.Raw<bool>(0xE84) = true;
    if (g_widgetMgr.m_w4BF0.Raw<struct CFeSpriteDef *>(0xE7C) == 0)
        g_widgetMgr.m_w4BF0.Raw<struct CFeSpriteDef *>(0xE7C) = g_feFade.m_texDict.Alloc(g_widgetMgr.m_w4BF0.Raw<int>(0xE74), g_widgetMgr.m_w4BF0.m_layer + 1);
    g_widgetMgr.m_w4BF0.Func_BC3E0();
    m_150 = false;
    m_answer = false;
    m_answered = false;
    m_152 = false;
    if (!g_buddyClient.m_connected) {
        m_state = 0;
        const unsigned short *text = g_textBank->strings[0x60];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[3].first <= 9)
            button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[3].first]];
        if (g_promptButtons[3].second <= 9)
            button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[3].second]];
        g_widgetMgr.m_w0E70.SetPromptTexts(3, text, button1, button2, 1, false);
        char host[0x100];
        int port;
        g_netSession.m_lobby.GetBuddyServer(host, sizeof(host), &port);
        g_buddyClient.Connect(g_netSession.m_lobby.m_gameList, g_lobbyRequestData, (int)host, port);
        g_widgetMgr.m_w4BF0.Raw<bool>(0xE84) = false;
        if (g_widgetMgr.m_w4BF0.Raw<struct CFeSpriteDef *>(0xE7C)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_w4BF0.m_layer + 1, g_widgetMgr.m_w4BF0.Raw<struct CFeSpriteDef *>(0xE7C));
            g_widgetMgr.m_w4BF0.Raw<struct CFeSpriteDef *>(0xE7C) = 0;
        }
    }
    return true;
}

int LobbyErrorTextId(int code);                 // 0x000FECE0 (code=EAX; net_014.cpp)

// Leaves the screen with the back cue (phase 4): the same four stores and the once-only cue
// as 0x83270's, inlined in three places of Slot0 (the compiler merges the copies).
static __forceinline void LeaveWithBackCue()
{
    g_feFade.m_result = 3;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = 4;
    PlayFeBackSound();
}

// State 0x13. The game's Slot0 keeps two separate arms that both call 0x93890: two equal functions the linker folded.
void COnlineScreen3ABF94::PollDialog19()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        EnterBrowse();
    }
}

// FUNCTION: 0x000923f0 ?Slot0@COnlineScreen3ABF94@@
// i1o 226 -> MATCH: `break` (not `return`) after the back cue of cases 0 and 1 keeps the top copy of the cue where the
// game has it; case 19 calls a twin of PollDialog4.
// The screen's per-frame update: the lobby kick-out, the buddy-server reconnect and the roster
// list size, then the per-state input polling (a jump table over m_state).
void COnlineScreen3ABF94::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;
    if (g_fe_57BD1C && (g_netSession.m_lobby.m_game->m_sysFlags & 0x80000)) {
        LeaveWithBackCue();
        return;
    }
    int state = m_state;
    if (state != 0 && state != 1 && !g_buddyClient.m_connected) {
        m_state = 0;
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        const unsigned short *text = g_textBank->strings[0x60];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[3].first <= 9)
            button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[3].first]];
        if (g_promptButtons[3].second <= 9)
            button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[3].second]];
        g_widgetMgr.m_w0E70.SetPromptTexts(3, text, button1, button2, 1, false);
        char host[0x100];
        int port;
        g_netSession.m_lobby.GetBuddyServer(host, sizeof(host), &port);
        g_buddyClient.Connect(g_netSession.m_lobby.m_gameList, g_lobbyRequestData, (int)host, port);
    }
    if (g_buddyClient.m_connected) {
        int count = BuddyApiRosterCount(g_buddyClient.m_ref);
        if (count == 0)
            count = 1;
        unsigned short first = g_widgetMgr.m_w4BF0.m_list.pos;
        int scroll = g_widgetMgr.m_w4BF0.m_scroll;
        m_view.count = (unsigned short)count;
        if (first + scroll == count)
            m_view.pos = (unsigned short)(scroll + first - 1);
        else
            m_view.pos = (unsigned short)(scroll + first);
    }
    switch (m_state) {
    case 0:
        if (g_buddyClient.m_connected) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            EnterBrowse();
            return;
        }
        if (!g_buddyClient.m_busy) {
            m_state = 1;
            g_widgetMgr.m_w0E70.Func_CCC90();
            const unsigned short *const *strings = g_textBank->strings;
            const unsigned short *text = strings[LobbyErrorTextId(g_buddyClient.m_error)];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[2].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
            if (g_promptButtons[2].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
            return;
        }
        if (g_widgetMgr.m_w0E70.Poll(0, true) != 1)
            return;
        LeaveWithBackCue();
        break;
    case 1:
        if (g_widgetMgr.m_w0E70.Poll(0, true) != 0)
            return;
        LeaveWithBackCue();
        break;
    case 5:
        {
            CLobbyClient *lobby = &g_netSession.m_lobby;    // `call [eax+0xc]`: through the vtable
            int status = lobby->GetRequestStatus();
            if (status <= 0 || status > 2)
                return;
            g_feFade.m_result = 0x20;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
        }
        return;
    case 6:
        if (g_game.input.MenuLeft(0)) {
            g_widgetMgr.m_w0F40.Func_CE080();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuRight(0)) {
            g_widgetMgr.m_w0F40.Func_CE140();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            g_widgetMgr.m_w0F40.Func_CE200();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuDown(0)) {
            g_widgetMgr.m_w0F40.Func_CE250();
            g_sfx.PlayKbMove();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            g_widgetMgr.m_w0F40.Func_CF2E0(g_widgetMgr.m_w0F40.m_page);
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed12(0)) {
            g_widgetMgr.m_w0F40.Func_CDF80();
            g_sfx.PlayKbSelect();
            return;
        }
        if (g_game.input.MenuPressed13(0)) {
            g_widgetMgr.m_w0F40.SelectPage2();
            g_sfx.PlayKbSelect();
            return;
        }
        {
            CPad *pads[kNumPads];
            g_game.input.GetPads(pads, 0);
            for (char i = 0; i < kNumPads; i++) {
                CPad *p = pads[i];
                bool pressed = false;
                if (p)
                    pressed = p->menu.rep[14].pressed != 0;
                if (pressed) {
                    g_widgetMgr.m_w0F40.SelectPage3();
                    g_sfx.PlayKbSelect();
                    return;
                }
            }
        }
        {
            CPad *pads[kNumPads];
            g_game.input.GetPads(pads, 0);
            for (char i = 0; i < kNumPads; i++) {
                CPad *p = pads[i];
                bool pressed = false;
                if (p)
                    pressed = p->menu.rep[15].pressed != 0;
                if (pressed) {
                    g_sfx.PlayKbSelect();
                    g_widgetMgr.m_w0F40.SelectPage4();
                    return;
                }
            }
        }
        if (g_game.input.MenuBack(0)) {
            CloseBusyDialog();
            g_sfx.PlayKbDelete();
            return;
        }
        return;
    case 2:
        PollRosterList();
        return;
    case 3:
        PollBrowseInput();
        return;
    case 4:
        PollDialog4();
        return;
    case 7:
        PollPageInput();
        return;
    case 8:
        PollDialog8();
        return;
    case 9:
    case 10:
        PollDialog10();
        return;
    case 11:
        PollBuddyPrompt();
        return;
    case 19:
        PollDialog19();
        return;
    case 12:
        PollMarkPrompt();
        return;
    case 13:
        PollUninvitePrompt();
        return;
    case 14:
        PollBlockPrompt();
        return;
    case 15:
        PollInvitePrompt0();
        return;
    case 16:
        PollInvitePrompt1();
        return;
    case 17:
        PollInvitePrompt2();
        return;
    case 18:
        if (g_widgetMgr.m_w0E70.Poll(0, true))
            return;
        g_widgetMgr.m_w0E70.Func_CCC90();
        g_sfx.Func_141440();
        EnterBrowse();
        return;
    case 20:
        PollDialog14();
        return;
    }
}

// FUNCTION: 0x00092b30 ?PollNameEntry@COnlineScreen3ABF94@@
// (`return` after state 9 and `break` after state 7 decide which CloseBusyDialog copy survives; both arms of the
// name test start with the same two stores.)
// States 9, 7 and 6: the name typed into the 0xF40 widget is added as a buddy (9), sent as a message (7)
// or copied into the entry (6).
void COnlineScreen3ABF94::PollNameEntry()
{
    switch (m_state) {
    case 9: {
        const UTF16 *name = g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4);
        if (WStrLen(name) > 0) {
            char *buddy = (char *)this + 4;
            UnicodeToUtf8(name, buddy, 0x10);
            if (_stricmp(buddy, (const char *)&g_netSession + 0x9704) == 0) {
                m_state = 10;
                g_widgetMgr.m_w4BF0.Raw<bool>(0xE84) = false;
                if (g_widgetMgr.m_w4BF0.Raw<struct CFeSpriteDef *>(0xE7C)) {
                    g_feFade.m_texDict.Free(g_widgetMgr.m_w4BF0.m_layer + 1, g_widgetMgr.m_w4BF0.Raw<struct CFeSpriteDef *>(0xE7C));
                    g_widgetMgr.m_w4BF0.Raw<struct CFeSpriteDef *>(0xE7C) = 0;
                }
                g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(2, g_textBank->strings[0x54], 0, false);
            } else {
                m_state = 10;
                g_widgetMgr.m_w4BF0.Raw<bool>(0xE84) = false;
                if (g_widgetMgr.m_w4BF0.Raw<struct CFeSpriteDef *>(0xE7C)) {
                    g_feFade.m_texDict.Free(g_widgetMgr.m_w4BF0.m_layer + 1, g_widgetMgr.m_w4BF0.Raw<struct CFeSpriteDef *>(0xE7C));
                    g_widgetMgr.m_w4BF0.Raw<struct CFeSpriteDef *>(0xE7C) = 0;
                }
                g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
                m_150 = false;
                m_152 = false;
                if (g_buddyClient.FindUser(buddy, (BuddyDoneT)LobbyAddDone, this) == 0) {
                    if (g_widgetMgr.m_w0E70.m_active)
                        g_widgetMgr.m_w0E70.Func_CCC90();
                    FeSetPrompt(0, g_textBank->strings[0x4B], 0xF, false);
                } else
                    EnterBrowse();
            }
        } else
            CloseBusyDialog();
        return;
    }
    case 7: {
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        if (WStrLen(g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4)) > 0) {
            char text[200];
            m_state = 8;
            UnicodeToUtf8(g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4), text, 200);
            g_buddyClient.m_110Done = OnlineShowPrompt;
            g_buddyClient.m_110User = this;
            int error = BuddyTranslateError(
                BuddyApiSendText(g_buddyClient.m_ref, m_name, text, BuddyErrorCallback, &g_buddyClient));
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
        } else
            CloseBusyDialog();
        break;
    }
    case 6:
        UnicodeToUtf8(g_widgetMgr.m_w0F40.Raw<const UTF16 *>(0x30D4), (char *)&m_34, 0xC8);
        m_state = 5;
        break;
    }
}

// FUNCTION: 0x00092e70 ?CloseBusyDialog@COnlineScreen3ABF94@@
// Each case has its own copy of the close: the compiler tail-merges them into one block, and the
// merged block keeps the game's `mov ecx; xor al,al; push 0` argument order (shared labels don't).
void COnlineScreen3ABF94::CloseBusyDialog()
{
    switch (m_state) {
    case 7:
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        EnterBrowse();
        break;
    case 9:
        g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
        EnterBrowse();
        break;
    }
}

// FUNCTION: 0x00092ea0 ?PollRosterList@COnlineScreen3ABF94@@
// The roster list: the pad's list keys re-open the prompt overlay for the selected buddy, accept opens
// the buddy actions, back plays the cue and the two extra pad buttons toggle the presence / open the pages.
void COnlineScreen3ABF94::PollRosterList()
{
    // The two pad arrays are separate scopes (a shared one moves `name` in the frame: R-frame, p397).
    char name[16];
    if (g_widgetMgr.m_w4BF0.Func_BC2F0()) {
        g_widgetMgr.m_w4BF0.Func_BC490(name);
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, name);
        if (entry)
            BuddyRosterIsMuted(entry);
        unsigned __int64 flags = g_widgetMgr.m_w0D80.Raw<unsigned __int64>(0x10);
        flags |= 4;
        if (g_widgetMgr.m_w0D80.m_active) {
            CFeWidget *widget = &g_widgetMgr.m_w0D80;
            widget->Release();
        }
        g_widgetMgr.m_w0D80.Func_D4700(flags, 3);
        return;
    }
    if (g_game.input.MenuAccept(0) && BuddyApiRosterCount(g_buddyClient.m_ref) > 0) {
        g_sfx.Func_141440();
        g_widgetMgr.m_w4BF0.Func_BC490(m_name);
        m_state = 3;
        Func_95510(0);
        g_widgetMgr.m_w4BF0.Release();
        g_widgetMgr.m_w6078.Release();
        return;
    }
    if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 3;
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
        return;
    }
    {
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[21].pressed != 0;
            if (pressed) {
                unsigned __int64 flags = g_widgetMgr.m_w0D80.Raw<unsigned __int64>(0x10);
                flags &= ~0x300000000ULL;       // bits 32/33: online / appear-offline hints
                g_sfx.Func_141440();
                if (g_buddyClient.m_state == BUDDYSTATE_6) {
                    g_buddyClient.m_state = BUDDYSTATE_ONLINE;
                    BuddyApiLogin(g_buddyClient.m_ref, g_buddyClient.m_password, g_buddyClient.m_locale);
                    BuddyApiPresence(g_buddyClient.m_ref, 1, g_buddyClient.m_presence, &g_buddyClient, 0);
                    flags |= 0x100000000ULL;
                } else {
                    g_buddyClient.m_state = BUDDYSTATE_6;
                    BuddyApiLogin(g_buddyClient.m_ref, g_buddyClient.m_password, g_buddyClient.m_locale);
                    BuddyApiPresence(g_buddyClient.m_ref, 0, g_buddyClient.m_presence, &g_buddyClient, 0);
                    flags |= 0x200000000ULL;
                }
                if (g_widgetMgr.m_w0D80.m_active) {
                    CFeWidget *widget = &g_widgetMgr.m_w0D80;
                    widget->Release();
                }
                g_widgetMgr.m_w0D80.Func_D4700(flags, 3);
                return;
            }
        }
    }
    {
        CPad *pads[kNumPads];
        g_game.input.GetPads(pads, 0);
        for (char i = 0; i < kNumPads; i++) {
            CPad *p = pads[i];
            bool pressed = false;
            if (p)
                pressed = p->menu.rep[22].pressed != 0;
            if (pressed) {
                m_state = 9;
                g_widgetMgr.m_w0F40.Func_CDDD0(true, 0);
                g_widgetMgr.m_w0F40.Func_D0120(0x280);
                g_widgetMgr.m_w0F40.Raw<int>(0x320C) = 0x10;
                return;
            }
        }
    }
}

// FUNCTION: 0x000931b0 ?PollBrowseInput@COnlineScreen3ABF94@@
// (formerly not matching: formerly not matching: `this` now arrives directly in EDI like the game (esc29: driver). Left: the game keeps ESI (MenuAccept\'s this) saved to every exit, ours shrink-wraps it (`pop esi` right after the MenuAccept test); ltcg-matching.md "does *not* shrink-wrap", unsolved; tried a named `CInput *in` local)
void COnlineScreen3ABF94::PollBrowseInput()
{
    if (g_game.input.MenuAccept(0) && !m_entries[m_pos].enabled) {
        g_sfx.Func_141440();
        Func_932B0();
        return;
    }
    if (g_game.input.MenuBack(0)) {
        EnterBrowse();
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuUp(0) && m_pos != 0) {
        m_pos--;
        return;
    }
    if (g_game.input.MenuDown(0) && (int)m_pos + 1 < (int)m_count)
        m_pos++;
}
bool LobbyGameInfoCb(bool ok, const char *name, int unused, int sessionId, int userId, bool flagB, unsigned flags, COnlineScreen3ABF94 *screen);
void LobbyPromptCb6(bool ok, void *user);
void LobbyPromptCb7(bool ok, COnlineScreen3ABF94 *screen);

// The text by value: the game copies the pointer onto its own stack slot before the call (0x93484).
static __forceinline void FormatPresence(CUtf8Text presence, unsigned short *out, const unsigned short *format)
{
    FormatWithText(presence, out, format);
}

// FUNCTION: 0x000932b0 ?Func_932B0@COnlineScreen3ABF94@@QAEXXZ (k2o 6 -> MATCH: the harness's FormatWithText stand-in no longer keeps the name's address; the link had 0 already. i8o 97 -> 6:FeSetPrompt per case instead of two hand-made shared tails (VC merges them itself), FormatPresence by value. Left: one scheduling pair before FormatWithText (`mov eax,[esp+0x10]` one row early). History: w56a 153 -> 97, instruction count now 378 vs 380: case 7's text is a named local loaded before the button loads (`text = strings[0x250 / 4]`: the game hoists it into EDI before the button indexes), promptA's `button2 = 0` declared before `button1 = 0` (the game's `xor ecx` before `xor edx`; case 7's and promptB's keep button1 first), the presence name as ONE `CUtf8Text name` whose `.text` GetPresence fills (frame 8 as the game, was 0x10 with a separate pointer local + copy); left: the game copies name.text through EAX onto itself (`mov eax,[esp+0x10] ... mov [esp+0x10],eax`, 2 rows; a COnlineName / CUtf8Text(name) temporary goes to a new slot = frame 0x10, 153), promptB's text lands in ECX and the button index in EDI (game EDI / ESI; promptA already matches), the zero of case 6 in EAX (game EBX), and the m_name `lea` pushes pick EDX/ECX/EAX in another order; promptB's `button2`-first order made no difference (152); esc389 BEHAVIOUR FIX: the third prompt's buttons are g_promptButtons[7] (0x3EBCD0, the game also reads [2] 0x3EBCA8 and [0] 0x3EBC98), not [4])
// Real extent 0x932B0-0x93845 (the start list's false start at 0x93500 lies inside it). The
// accept action of the browse list: switch on the selected entry's value (17-entry jump table at
// 0x93848; 6 and 16 share an arm) that starts the matching buddy/lobby request and opens its
// prompt. Structure, callee order, constants and case order follow the game; differs (311 diff
// lines): the game keeps this in EDI with a frame of 8 (ours EBX, 0x10), and the callee stand-ins
// harness/frontend/online/C_vt_003ABF94.p520.cpp are not yet shaped like the originals (the
// CBuddyList IsJoinable/GetPresence stand-ins get this on the stack / EDX instead of ECX, SetPrompt's
// prompt arrives in EAX instead of ESI), which shifts every case. Tried: one pass of stand-in
// tuning (shift-count `this`, prompt used after two calls); not yet tried: gotos vs per-case tails.
void COnlineScreen3ABF94::Func_932B0()
{
    bool joinable;
    switch (m_values[m_pos]) {
    case 0:
        m_state = 4;
        g_netSession.m_lobby.QueryOnline(m_name, (int)LobbyGameInfoCb, (int)this);
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(0, g_textBank->strings[0xA8 / 4], 0xF, false);
        return;
    case 7:
        m_state = 0x12;
        if (g_buddyClient.InviteToGame(m_name, LobbyPromptCb6, this) == 0) {
            if (g_widgetMgr.m_w0E70.m_active)
                g_widgetMgr.m_w0E70.Func_CCC90();
            FeSetPrompt(0, g_textBank->strings[0x24C / 4], 0xF, false);
            return;
        }
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x250 / 4], 0xF, false);
        return;
    case 8:
        ((CBuddyList *)&g_buddyClient)->IsJoinable(m_name, &joinable);
        if (joinable) {
            g_buddyClient.Decline(m_name, 0, 0);
            m_state = 4;
            g_netSession.m_lobby.QueryOnline(m_name, (int)LobbyGameInfoCb, (int)this);
            if (g_widgetMgr.m_w0E70.m_active)
                g_widgetMgr.m_w0E70.Func_CCC90();
            FeSetPrompt(0, g_textBank->strings[0xA8 / 4], 0xF, false);
            return;
        } else {
            int r = g_buddyClient.Accept(m_name, 0, 0);
            if (r == 0 || r == 0x12) {
                CUtf8Text presence;
                ((CBuddyList *)&g_buddyClient)->GetPresence(m_name, &presence.text);
                FormatPresence(presence, *(unsigned short **)m_pad138, g_textBank->strings[0x280 / 4]);
                if (g_widgetMgr.m_w0E70.m_active)
                    g_widgetMgr.m_w0E70.Func_CCC90();
                g_widgetMgr.m_w0E70.SetPrompt(3, *(unsigned short **)m_pad138, 0xF, false);
                m_state = 0x14;
            }
        }
        return;
    case 9:
        g_buddyClient.Decline(m_name, 0, 0);
        EnterBrowse();
        return;
    case 10:
        g_buddyClient.CancelInvite(m_name, 0, 0);
        EnterBrowse();
        return;
    case 1:
        m_state = 7;
        g_widgetMgr.m_w0F40.Func_CDDD0(true, 0);
        g_widgetMgr.m_w0F40.Func_D0120(0x27E);
        return;
    case 2:
        g_feFade.m_result = 0x25;
        goto startSound;
    case 3:
        strncpy((char *)this + 4, m_name, 0x10);
        g_feFade.m_result = 0x2C;
    startSound:
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        if (g_sfx.m_started)
            return;
        g_sfx.m_started = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        return;
    case 4:
        m_state = 0xC;
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(7, g_textBank->strings[0x11C / 4], 5, false);
        return;
    case 5:
        m_state = 0xD;
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(7, g_textBank->strings[0x30AC / 4], 5, false);
        return;
    case 12:
        m_state = 0xF;
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(7, g_textBank->strings[0xDC / 4], 5, false);
        return;
    case 13:
        m_state = 0x10;
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(7, g_textBank->strings[0xEC / 4], 5, false);
        return;
    case 14:
        m_state = 0x11;
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(7, g_textBank->strings[0xFC / 4], 5, false);
        return;
    case 15:
        m_pad0f0 = 0;
        m_state = 0x13;
        if (g_buddyClient.AskFriend(m_name, (BuddyDoneT)LobbyPromptCb7, this)) {
            LobbyPromptCb7(false, this);
            return;
        }
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(0, g_textBank->strings[0x144 / 4], 0xF, false);
        return;
    case 6:
    case 16:
        m_pad0f0 = 0;
        m_answer = false;
        m_state = 0xB;
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(7, g_textBank->strings[0xCC / 4], 5, false);
        return;
    case 11:
        m_state = 0xE;
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        {   // FeSetPrompt written out, the second button first (the game's `xor ecx` / `xor edx` order in the kept copy)
            const unsigned short *text = g_textBank->strings[0x10C / 4];
            const unsigned short *button2 = 0;
            const unsigned short *button1 = 0;
            if (g_promptButtons[7].first <= 9)        // esc389: the game reads 0x3EBCD0 = [7] (prompt 7)
                button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[7].first]];
            if (g_promptButtons[7].second <= 9)
                button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[7].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(7, text, button1, button2, 5, false);
        }
        return;
    }
}

// FUNCTION: 0x00093890 ?PollDialog4@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::PollDialog4()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        EnterBrowse();
    }
}

// FUNCTION: 0x000938c0 ?PollPageInput@COnlineScreen3ABF94@@
// The three Play tails (CE080/CE140/CE200 arms) merge at the first copy: one if / else if chain with no
// `return` in the arms (esc108 rule; esc109, was 59 with returns + goto).
// The page list's navigation of the 0xF40 widget by the pads and the menu buttons; back closes the
// busy dialog.
void COnlineScreen3ABF94::PollPageInput()
{
    CONV_STACK_THIS();
    CB3OnScreenKeyboardComponent &w = g_widgetMgr.m_w0F40;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    bool hit = false;
    for (char i = 0; i < kNumPads; i++) {
        CPad *p = pads[i];
        if (p && p->menu.rep[0].pressed) {
            hit = true;
            break;
        }
    }
    if (hit) {
        w.Func_CE080();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuRight(0)) {
        w.Func_CE140();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuUp(0)) {
        w.Func_CE200();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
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
        if (g_game.input.MenuBack(0)) {
            CloseBusyDialog();
            g_sfx.PlayKbDelete();
        }
    }
}

// FUNCTION: 0x00093af0 ?PollDialog8@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::PollDialog8()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        EnterBrowse();
        PlayFeStartSound();
    }
}

// FUNCTION: 0x00093b60 ?PollDialog10@COnlineScreen3ABF94@@
// State 0xA: once the typed name is confirmed it is matched (ignoring case) against the roster and
// the answer is asked; accepting it moves on to state 3, else the list is shown again. In the other
// states the page list is steered by the menu keys.
void COnlineScreen3ABF94::PollDialog10()
{
    CONV_STACK_THIS();
    char rosterName[0x10];
    CPad *pads[kNumPads];
    if (m_state == 0xA) {
        if (m_152) {
            bool wasFound = m_150;
            m_152 = false;
            if (wasFound) {
                m_150 = false;
                int index = 0;
                const char *name;
                bool finished = false;
                while (!finished) {
                    name = BuddyApiNameAt(g_buddyClient.m_ref, index);
                    if (!name) {
                        finished = true;
                    } else {
                        strncpy(rosterName, name, 0x10);
                        index++;
                        if (_stricmp(rosterName, m_pad04) == 0) {
                            m_150 = true;
                            strcpy(m_pad04, rosterName);
                        }
                    }
                }
            }
            if (m_150) {
                g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(2, g_textBank->strings[0x4C], 0, false);
            } else {
                g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(2, g_textBank->strings[0x4D], 0, false);
            }
        }
        if (g_widgetMgr.m_w0E70.Poll(0, true) != 0)
            return;
        if (m_150) {
            m_150 = false;
            strcpy(m_name, &m_pad04[0]);
            m_state = 3;
            g_widgetMgr.m_w0E70.Func_CCC90();
            if (g_widgetMgr.m_w4BF0.m_active) {
                g_widgetMgr.m_w4BF0.Release();
                g_widgetMgr.m_w6078.Release();
            }
            Func_95510(1);
        } else {
            g_widgetMgr.m_w0E70.Func_CCC90();
            EnterBrowse();
            g_sfx.Func_141440();
        }
        return;
    }
    CB3OnScreenKeyboardComponent &keyboard = g_widgetMgr.m_w0F40;
    if (g_game.input.MenuLeft(0)) {
        keyboard.Func_CE080();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuRight(0)) {
        keyboard.Func_CE140();
        g_sfx.Play(g_sfx.m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);
    } else if (g_game.input.MenuUp(0)) {
        keyboard.Func_CE200();
        g_sfx.PlayKbMove();
    } else if (g_game.input.MenuDown(0)) {
        keyboard.Func_CE250();
        g_sfx.PlayKbMove();
    } else if (g_game.input.MenuAccept(0)) {
        keyboard.Func_CF2E0(keyboard.m_page);
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressed12(0)) {
        keyboard.Func_CDF80();
        g_sfx.PlayKbSelect();
    } else if (g_game.input.MenuPressed13(0)) {
        keyboard.SelectPage2();
        g_sfx.PlayKbSelect();
    } else {
        g_game.input.GetPads(pads, 0);
        for (char padIndex = 0; padIndex < kNumPads; padIndex++) {
            CPad *pad = pads[padIndex];
            bool pressed = false;
            if (pad)
                pressed = pad->menu.rep[14].pressed != 0;
            if (pressed) {
                keyboard.SelectPage3();
                g_sfx.PlayKbSelect();
                return;
            }
        }
        g_game.input.GetPads(pads, 0);
        for (char padIndex = 0; padIndex < kNumPads; padIndex++) {
            CPad *pad = pads[padIndex];
            bool pressed = false;
            if (pad)
                pressed = pad->menu.rep[15].pressed != 0;
            if (pressed) {
                g_sfx.PlayKbSelect();
                keyboard.SelectPage4();
                return;
            }
        }
        if (g_game.input.MenuBack(0)) {
            CloseBusyDialog();
            g_sfx.PlayKbDelete();
        }
    }
}

// FUNCTION: 0x00093f40 ?PollBuddyPrompt@COnlineScreen3ABF94@@
// Original bug kept: when no request is started, case 0 tests r uninitialised (the game reads
// the dead stack slot that pending shared, `mov eax,[esp+0x1c]`).
// The buddy action prompts (sub state in m_pad0f0): the answer to the first prompt starts an
// uninvite / remove / invite request, each follow-up prompt chains the next request, 4 shows the result.
void COnlineScreen3ABF94::PollBuddyPrompt()
{
    CONV_STACK_THIS();
    int result = g_widgetMgr.m_w0E70.Poll(0, true);
    int r;
    bool inGame;
    bool pending;
    switch (SubState()) {
    case 0:
        if (result == 4) {
            bool flag;
            g_sfx.Func_141440();
            m_answer = false;
            m_answered = false;
            g_buddyClient.IsMuted(m_name, &flag);
            g_buddyClient.IsTemp(m_name, &inGame);
            g_buddyClient.IsFriend(m_name, &pending);
            if (flag) {
                SubState() = 1;
                r = g_buddyClient.Unmute(m_name, (BuddyDoneT)LobbyPromptCb2, this);
            } else if (inGame) {
                SubState() = 2;
                r = g_buddyClient.RemoveBuddy(m_name, (BuddyDoneT)LobbyPromptCb2, this);
            } else if (pending) {
                SubState() = 3;
                r = g_buddyClient.RemoveFriend(m_name, (BuddyDoneT)LobbyPromptCb2, this);
            }
            if (r == 0) {
                g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(0, g_textBank->strings[0x34], 0xF, false);
                return;
            }
            SubState() = 4;
            g_widgetMgr.m_w0E70.Func_CCC90();
            FeSetPrompt(2, g_textBank->strings[0x36], 0, false);
        } else if (result == 5) {
            g_sfx.Func_141480();
            g_widgetMgr.m_w0E70.Func_CCC90();
            EnterBrowse();
        }
        break;
    case 1:
        if (!m_answered)
            return;
        if (m_answer) {
            m_answered = false;
            g_buddyClient.IsTemp(m_name, &inGame);
            g_buddyClient.IsFriend(m_name, &pending);
            if (inGame) {
                SubState() = 2;
                r = g_buddyClient.RemoveBuddy(m_name, (BuddyDoneT)LobbyPromptCb2, this);
            } else if (pending) {
                SubState() = 3;
                r = g_buddyClient.RemoveFriend(m_name, (BuddyDoneT)LobbyPromptCb2, this);
            } else {
                SubState() = 4;
                g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(2, g_textBank->strings[0x35], 0, false);
                return;
            }
            if (r == 0)
                return;
        }
        SubState() = 4;
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x36], 0, false);
        break;
    case 2:
        if (!m_answered)
            return;
        if (m_answer) {
            m_answered = false;
            g_buddyClient.IsFriend(m_name, &pending);
            if (pending) {
                SubState() = 3;
                r = g_buddyClient.RemoveFriend(m_name, (BuddyDoneT)LobbyPromptCb2, this);
            } else {
                SubState() = 4;
                g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(2, g_textBank->strings[0x35], 0, false);
                return;
            }
            if (r == 0)
                return;
        }
        SubState() = 4;
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x36], 0, false);
        break;
    case 3:
        if (!m_answered)
            return;
        SubState() = 4;
        if (m_answer) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            FeSetPrompt(2, g_textBank->strings[0x35], 0, false);
        } else {
            g_widgetMgr.m_w0E70.Func_CCC90();
            FeSetPrompt(2, g_textBank->strings[0x36], 0, false);
        }
        break;
    case 4:
        if (result == 0) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            EnterBrowse();
            g_sfx.Func_141440();
        }
        break;
    }
}

// FUNCTION: 0x000942b0 ?PollMarkPrompt@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::PollMarkPrompt()
{
    int result = g_widgetMgr.m_w0E70.Poll(0, true);
    if (result == 4) {
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        bool ready;
        if (!entry)
            ready = false;
        else
            ready = BuddyRosterIsMuted(entry) == 1;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        if (!ready) {
            g_buddyClient.m_F0Done = (BuddyDoneT)LobbyPromptCb0;
            g_buddyClient.m_F0User = this;
            if (BuddyTranslateError(BuddyApiMute(g_buddyClient.m_ref, m_name, BuddyF0Callback, &g_buddyClient)) == 0) {
                entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
                if (entry)
                    BuddyRosterSetMark(entry, 0);
                g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(0, g_textBank->strings[0x48], 0xF, false);
                return;
            }
            g_widgetMgr.m_w0E70.Func_CCC90();
            FeSetPrompt(2, g_textBank->strings[0x4A], 0, false);
            return;
        }
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x4A], 0, false);
    } else {
        if (result == 5) {
            g_sfx.Func_141480();
            m_state = 3;
            g_widgetMgr.m_w0E70.Func_CCC90();
        } else if (result == 0) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            EnterBrowse();
            g_sfx.Func_141440();
        }
    }
}

// FUNCTION: 0x000944b0 ?PollUninvitePrompt@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::PollUninvitePrompt()
{
    int result = g_widgetMgr.m_w0E70.Poll(0, true);
    if (result == 4) {
        BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
        bool ready;
        if (!entry)
            ready = false;
        else
            ready = BuddyRosterIsMuted(entry) == 1;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        if (ready) {
            g_buddyClient.m_F8Done = (BuddyDoneT)LobbyPromptCb1;
            g_buddyClient.m_FC = (int)this;
            if (BuddyTranslateError(BuddyApiUnmute(g_buddyClient.m_ref, m_name, BuddyF8Callback, &g_buddyClient)) == 0) {
                g_widgetMgr.m_w0E70.Func_CCC90();
                FeSetPrompt(0, g_textBank->strings[0xc2c], 0xF, false);
                return;
            }
            g_widgetMgr.m_w0E70.Func_CCC90();   // own copy: the game hoists its `mov ecx` above the error test
            FeSetPrompt(2, g_textBank->strings[0xc2e], 0, false);
            return;
        }
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0xc2e], 0, false);
    } else {
        if (result == 5) {
            g_sfx.Func_141480();
            m_state = 3;
            g_widgetMgr.m_w0E70.Func_CCC90();
        } else if (result == 0) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            EnterBrowse();
            g_sfx.Func_141440();
        }
    }
}

// FUNCTION: 0x00094690 ?PollBlockPrompt@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::PollBlockPrompt()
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
        bool ready = false;
        if (entry) {
            ready = BuddyRosterIsAsked(entry) == 1;
            if (ready) {
                g_buddyClient.m_blockDone = (BuddyDoneT)PromptCallbackB;
                g_buddyClient.m_blockUser = this;
                error = BuddyTranslateError(
                    BuddyApiAnswerFriend(g_buddyClient.m_ref, m_name, 2, BuddyBlockCallback, &g_buddyClient));
                if (error == 0 && ready) {
                    g_widgetMgr.m_w0E70.Func_CCC90();
                    FeSetPrompt(0, g_textBank->strings[0x44], 0xF, false);
                    return;
                }
                g_widgetMgr.m_w0E70.Func_CCC90();   // own copy: the game hoists its `mov ecx` above the error test
                FeSetPrompt(2, g_textBank->strings[0x46], 0, false);
                return;
            }
        }
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x46], 0, false);
    } else {
        if (result == 5) {
            g_sfx.Func_141480();
            m_state = 3;
        } else if (result == 0) {
            g_sfx.Func_141440();
            EnterBrowse();
        } else
            return;
        g_widgetMgr.m_w0E70.Func_CCC90();
    }
}

// FUNCTION: 0x00094860 ?PollInvitePrompt0@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::PollInvitePrompt0()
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
        bool ready = false;
        if (entry) {
            ready = BuddyRosterAskedUs(entry) == 1;
            if (ready) {
                g_buddyClient.m_blockDone = (BuddyDoneT)LobbyPromptCb3;
                g_buddyClient.m_blockUser = this;
                error = BuddyTranslateError(
                    BuddyApiAnswerFriend(g_buddyClient.m_ref, m_name, 0, BuddyBlockCallback, &g_buddyClient));
                if (error == 0 && ready) {
                    g_widgetMgr.m_w0E70.Func_CCC90();
                    FeSetPrompt(0, g_textBank->strings[0x38], 0xF, false);
                    return;
                }
                g_widgetMgr.m_w0E70.Func_CCC90();   // own copy: the game hoists its `mov ecx` above the error test
                FeSetPrompt(2, g_textBank->strings[0x3a], 0, false);
                return;
            }
        }
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x3a], 0, false);
    } else {
        if (result == 5) {
            g_sfx.Func_141480();
            m_state = 3;
            g_widgetMgr.m_w0E70.Func_CCC90();
        } else if (result == 0) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            EnterBrowse();
            g_sfx.Func_141440();
        }
    }
}

// FUNCTION: 0x00094a30 ?PollInvitePrompt1@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::PollInvitePrompt1()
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
        bool ready = false;
        if (entry) {
            ready = BuddyRosterAskedUs(entry) == 1;
            if (ready) {
                g_buddyClient.m_blockDone = (BuddyDoneT)LobbyPromptCb4;
                g_buddyClient.m_blockUser = this;
                error = BuddyTranslateError(
                    BuddyApiAnswerFriend(g_buddyClient.m_ref, m_name, 1, BuddyBlockCallback, &g_buddyClient));
                if (error == 0 && ready) {
                    g_widgetMgr.m_w0E70.Func_CCC90();
                    FeSetPrompt(0, g_textBank->strings[0x3c], 0xF, false);
                    return;
                }
                g_widgetMgr.m_w0E70.Func_CCC90();   // own copy: the game hoists its `mov ecx` above the error test
                FeSetPrompt(2, g_textBank->strings[0x3e], 0, false);
                return;
            }
        }
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x3e], 0, false);
    } else {
        if (result == 5) {
            g_sfx.Func_141480();
            m_state = 3;
            g_widgetMgr.m_w0E70.Func_CCC90();
        } else if (result == 0) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            g_sfx.Func_141440();
            EnterBrowse();
        }
    }
}

// FUNCTION: 0x00094c00 ?PollInvitePrompt2@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::PollInvitePrompt2()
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
        bool ready = false;
        if (entry) {
            ready = BuddyRosterAskedUs(entry) == 1;
            if (ready) {
                g_buddyClient.m_blockDone = (BuddyDoneT)LobbyPromptCb5;
                g_buddyClient.m_blockUser = this;
                error = BuddyTranslateError(
                    BuddyApiAnswerFriend(g_buddyClient.m_ref, m_name, 3, BuddyBlockCallback, &g_buddyClient));
                if (error == 0 && ready) {
                    g_widgetMgr.m_w0E70.Func_CCC90();
                    FeSetPrompt(0, g_textBank->strings[0x40], 0xF, false);
                    return;
                }
                g_widgetMgr.m_w0E70.Func_CCC90();   // own copy: the game hoists its `mov ecx` above the error test
                FeSetPrompt(2, g_textBank->strings[0x42], 0, false);
                return;
            }
        }
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x42], 0, false);
    } else {
        if (result == 5) {
            g_sfx.Func_141480();
            m_state = 3;
            g_widgetMgr.m_w0E70.Func_CCC90();
        } else if (result == 0) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            g_sfx.Func_141440();
            EnterBrowse();
        }
    }
}

// FUNCTION: 0x00094dd0 ?LobbyAddDone@@YAX_NPAVCOnlineScreen3ABF94@@@Z
// FindUser's done callback (state 10, PollNameEntry): keeps the answer for the next poll.
void LobbyAddDone(bool ok, COnlineScreen3ABF94 *screen)
{
    screen->m_150 = ok;
    screen->m_152 = true;
}

// FUNCTION: 0x00094df0 ?LobbyPromptCb2@@YAX_NPAVCOnlineScreen3ABF94@@@Z
void LobbyPromptCb2(bool ok, COnlineScreen3ABF94 *screen)
{
    screen->m_answer = ok;
    screen->m_answered = true;
    if (screen->m_state == 10) {
        if (ok) {
            g_widgetMgr.m_w0E70.Func_CCC90();
            FeSetPrompt(2, g_textBank->strings[0x4c], 0, false);
        } else {
            g_widgetMgr.m_w0E70.Func_CCC90();
            FeSetPrompt(2, g_textBank->strings[0x4d], 0, false);
        }
    }
}

// The result prompts of lobby requests: leave the previous dialog and ask `ok ? yes : no`.
// Each branch makes its own FeSetPrompt call; the compiler tail-merges the two inlined copies, which gives the
// game's register choice in the shared tail (esc8; one call after the if/else does not match).
// FUNCTION: 0x00094e90 ?LobbyPromptCb0@@YAX_NPAX@Z
void LobbyPromptCb0(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x49], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x4a], 0, false);
    }
}

// FUNCTION: 0x00094f10 ?LobbyPromptCb1@@YAX_NPAX@Z
void LobbyPromptCb1(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0xc2d], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0xc2e], 0, false);
    }
}

// FUNCTION: 0x00094f90 ?LobbyPromptCb7@@YAX_NPAVCOnlineScreen3ABF94@@@Z
void LobbyPromptCb7(bool ok, COnlineScreen3ABF94 *screen)
{
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    if (ok) {
        screen->EnterBrowse();
        return;
    }
    FeSetPrompt(2, g_textBank->strings[0x53], 0, false);
}

// FUNCTION: 0x00095010 ?LobbyPromptCb3@@YAX_NPAX@Z
void LobbyPromptCb3(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x39], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x3a], 0, false);
    }
}

// FUNCTION: 0x00095090 ?LobbyPromptCb4@@YAX_NPAX@Z
void LobbyPromptCb4(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x3d], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x3e], 0, false);
    }
}

// FUNCTION: 0x00095110 ?LobbyPromptCb5@@YAX_NPAX@Z
void LobbyPromptCb5(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x41], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x42], 0, false);
    }
}

// FUNCTION: 0x00095190 ?LobbyGameInfoCb@@YA_N_NPBDHHH0IPAVCOnlineScreen3ABF94@@@Z (MATCH m13s, 39 -> 0: `if (!ok) {..} if (ok) {..}` instead of a goto to the prompt, plus `goto session`; each alone 39 / 237. History, i1o 117 -> 39: one whole FeSetPrompt call per region text, the start sound's first arm returns itself, the timer read into a local before the stores; left: the 0xB27 load stands at the function's end in the game, ours after the userId block, and EAX/ECX/EDX one step off from the first bank load; block at the end / inline test / early exits: 39 to 399; esc421 202 -> 117: the region test is ONE shared block reached from both alt arms (`if (alt) { if (pal) goto regionOk; } else if (!pal) goto regionOk;` then CCC90 + `text = alt ? B28 : B27`): the game re-tests alt (bl) after CCC90, so alt is not constant in that block, and alt is computed into EBX at entry again; tried `alt ? !pal : pal` (172, sete), `(alt && !pal) || (!alt && pal)` and goto-into-else-if (225), the block written per arm with an inline text helper (229: alt folds per arm), FeSetPrompt called in the region block (165); left: the game's region block also carries the prompt tail's first loads (strings, button id, two zero registers) and jumps into the shared tail after them (cross-jump), the B27 load at the function end; earlier: the game has no frame (no push ebp/and esp, flags/ok read straight from [esp+N], bl=flags bit 4, edi holds the prompt text into one shared SetPromptTexts tail); ours becomes an `and esp,-8` provider (ebp frame, push ecx) because the shared ONL_ALIGNED_CALLEE stand-ins (CCC90, CDDD0, EnterBrowse) make >= 4 W callees, so everything shifts; tried: ternary/nested-if/goto-to-shared-prompt shapes; hk2_04: alt as bool/unsigned char/int (int 223 worse, bool 202), alt declared inside the userId arm, text=0 init, int 0 stores for the bool fields: all 202; suspect: the game keeps flags (alt) in EBX from entry and uses immediate zeros, ours CSEs a zero into EBX and sinks alt into the userId arm; best score 202)
// The lobby's answer for a game lookup: shows an error prompt, or stores the host and session ids in
// the screen and moves it to its next state.
bool LobbyGameInfoCb(bool ok, const char *name, int unused, int sessionId, int userId, bool flagB,
                     unsigned flags, COnlineScreen3ABF94 *screen)
{
    bool alt = (flags >> 4) & 1;                // the message: 0xB28 = a 60 Hz-only game on a PAL50 box, 0xB27 the reverse
    if (!ok) {
        g_netSession.m_lobby.m_failed = false;
        g_netSession.m_lobby.m_busy = false;
        g_netSession.m_lobby.m_aborted = true;
    }
    if (ok) {                                   // not an `else`: the second test puts the error prompt in front (m13s)
        if (userId == 0)
            goto session;
        if (alt) {
            if (g_graphicsManager.m_pal50)
                goto regionOk;
        } else if (!g_graphicsManager.m_pal50) {
            goto regionOk;
        }
        g_widgetMgr.m_w0E70.Func_CCC90();
        const unsigned short **strings = g_textBank->strings;
        if (alt)
            FeSetPrompt(2, strings[0xB28], 0, false);
        else
            FeSetPrompt(2, strings[0xB27], 0, false);
        return true;
    regionOk:
        if (userId > 0) {
            strncpy(screen->m_hostName, name, 0x20);
            screen->m_userId = userId;
            screen->m_sessionId = sessionId;
            if (g_fe_57BD1C) {
                if (g_netSession.m_lobby.m_userId == userId) {
                    g_widgetMgr.m_w0E70.Func_CCC90();
                    screen->EnterBrowse();
                    return true;
                }
                g_netSession.Func_1B7CC0();
                g_netSession.m_lobby.Func_1BAF70();
            }
            if (!flagB) {
                screen->m_34 = false;
                screen->m_state = 5;
                return true;
            }
            screen->m_state = 6;
            g_widgetMgr.m_w0E70.Func_CCC90();
            CB3OnScreenKeyboardComponent &panel = g_widgetMgr.m_w0F40;
            panel.Func_CDDD0(true, 0);
            panel.m_3208 = 0xC43;
            panel.Func_CED80B(panel.m_18 ^ panel.m_19, panel.m_1A, panel.m_1B);
            panel.Raw<int>(0x320C) = 0x11;
            panel.SetText(g_textBank->strings[0x9AA], true);
            return true;
        }
    session:
        if (sessionId > 0) {
            strncpy(screen->m_hostName, g_lobbyRequestData, 0x20);
            float timer = g_feFadeDuration;
            screen->m_sessionId = sessionId;
            screen->m_34 = false;
            g_feFade.m_result = 0x1F;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = timer;
            g_feFade.m_phase = 3;
            if (!g_sfx.m_started) {
                g_sfx.m_started = true;
                if (g_sfx.m_enabled) {
                    g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, true, 0.0f);
                    return true;
                }
                g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, false, 0.0f);
            }
            return true;
        }
    }
    g_widgetMgr.m_w0E70.Func_CCC90();
    FeSetPrompt(2, g_textBank->strings[0x2B], 0, false);
    return true;
}

// FUNCTION: 0x00095430 ?EnterBrowse@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::EnterBrowse()
{
    m_state = 2;
    if (!g_widgetMgr.m_w4BF0.m_active)
        g_widgetMgr.m_w4BF0.Func_BAB00((int)m_buf158);
    g_widgetMgr.m_w4BF0.Raw<bool>(0xE84) = true;
    if (g_widgetMgr.m_w4BF0.Raw<struct CFeSpriteDef *>(0xE7C) == 0)
        g_widgetMgr.m_w4BF0.Raw<struct CFeSpriteDef *>(0xE7C) = g_feFade.m_texDict.Alloc(g_widgetMgr.m_w4BF0.Raw<int>(0xE74), g_widgetMgr.m_w4BF0.m_layer + 1);
    g_widgetMgr.m_w4BF0.Func_BC3E0();
    if (g_widgetMgr.m_w0C8C.m_active)
        g_widgetMgr.m_w0C8C.Func_E3980();
    if (!g_widgetMgr.m_w6078.m_active)
        g_widgetMgr.m_w6078.Init(&kScrollBarAnchor, &kScrollBarPivot, &m_view, krBrowseScrollSpanY);
    unsigned __int64 flags = PromptMask(0x105, 6);
    if (g_buddyClient.m_state != BUDDYSTATE_6)
        flags = PromptMask(0x105, 5);
    CFeWidget *prompt = &g_widgetMgr.m_w0D80;  // released through the vtable (`call [edx+4]`)
    if (g_widgetMgr.m_w0D80.m_active)
        prompt->Release();
    g_widgetMgr.m_w0D80.Func_D4700(flags, 3);
}

extern "C" int BuddyRosterIsJoinable(BuddyRosterT *entry);   // 0x002113D0 (peerjoin.h declares it over BuddyT)
extern const float krOnlineDownArrowAnchorX;  // 0x00571968
extern const float krLobbyLabelPivotX;  // 0x00571920
extern const float krScrollLobbyAnchorY;  // 0x005718A4
extern const float krRowPitch;  // 0x005718AC the row pitch
extern const float krVSelectScrollArrowOffset;  // 0x0057190C
extern const float krScrollBarClearance;  // 0x00571950
extern float g_fe_5718C8;               // 0x005718C8

// AddEntry expanded in place (the game inlines it at some sites and calls 0x92160 at others).
static __forceinline void AddEntryHere(COnlineScreen3ABF94 *s, int textId, int value)
{
    COnlineScreen3ABF94::SEntry *entry = &s->m_entries[s->m_numEntries];
    entry->text = g_textBank->strings[textId];
    entry->enabled = false;
    s->m_values[s->m_numEntries] = value;
    s->m_numEntries++;
}

// The same without the count bump (Func_95510's last entry of each path shares one increment).
static __forceinline void StoreEntryHere(COnlineScreen3ABF94 *s, int textId, int value)
{
    COnlineScreen3ABF94::SEntry *entry = &s->m_entries[s->m_numEntries];
    entry->text = g_textBank->strings[textId];
    entry->enabled = false;
    s->m_values[s->m_numEntries] = value;
}

// CFeSprite::SetImage with the Draw2DImage callback, expanded in place.
static __forceinline void SetImageHere(CFeSprite *spr, const CVec2 &pos, const CVec2 &pivot, const CVec2 &size,
                                       const CVec4 *colour, CTexture *texture, const CVec2 *uv0, const CVec2 *uv1, int flags)
{
    CFeImageCtx *ctx = (CFeImageCtx *)((char *)spr + 0x20);
    ((int *)ctx)[4] = (int)texture;
    ((int *)ctx)[5] = flags;
    CVec2 *uv = (CVec2 *)ctx;
    uv[0] = *uv0;
    uv[1] = *uv1;
    CVec2 off = size * pivot;
    spr->pos = pos - off;
    spr->size = size;
    spr->colour = *colour;
    spr->draw = (PFN_FeSpriteFn)Draw2DImage;
}

// CB3ScrollVSelectComponent::MoveBar expanded in place (the same body as src/frontend/widgets/C_vt_003AB588.cpp).
static __forceinline void SlideBarHere(CB3ScrollVSelectComponent *w, float t)
{
    int idx = w->Raw<signed char>(0x59);
    CFeSpriteDef *row = w->Raw<CFeSpriteDef *>(0x14 + idx * 4);
    float rowTop = row->size.x;
    float top = krScrollBarClearance + rowTop;
    CFeSpriteSetup *bar = (CFeSpriteSetup *)w->Raw<void *>(0x38);
    float base = g_fe_5718C8;
    t = (top - base) * t + base;
    float diff = t - top;
    CVec2 pivot(0.0f, 0.5f);
    CVec2 anchor(diff * -0.5f, (float)idx * krRowPitch + w->Raw<float>(0x40));
    float a = w->Raw<float>(0x44) - w->Raw<float>(0x4C) * rowTop;
    bar->SetupBar(&anchor, &pivot, diff + 640.0f, a, t, &g_feFade.m_white);
}

// FUNCTION: 0x00095510 ?Func_95510@COnlineScreen3ABF94@@QAEX_N@Z (MATCH i8o, 262 -> 0, with one behaviour fix (the down arrow's y): the list set-up in the form of the solved Activate 0x90FC0 (row layer, no pitch / zero locals, SetImageHere by reference), the first arrow colour assigned after `y`; harness: Func_E3140 writes XMM0-3 only, a second SetupBar site. History: w56a 396 -> 329: the row sprite stores through `CFeSpriteDef **rowSprites = &w->Raw<..>(0x14)` + `rowSprites[i]` (the game's `[esi*4 + 0x550BD0]` indexed store; `Raw<>(0x14 + i*4)` strength-reduces to `add edi,4`: 362 -> 329; the loop still hoists layer+1 into EDI where the game recomputes it from its spilled layer [esp+0x18]), the up arrow's y in a `float y` computed before the colour test, as CB3ScrollVSelectComponent::Setup 0xE2D80 (the game: cvtsi2ss..subss before `jne`); left: the game keeps each arrow colour in a stack CVec4 ([esp+0x30], movaps in both arms) where ours holds it in XMM4 (the same open issue as Setup 0xE2D80 / Activate 0x90FC0: the game holds ~8 XMM values there), which also puts the CVec2 temps in fresh slots (frame +0xC: the game shares them with the dead byte locals); the row loop is `[esi*4 + 0x550BD0]` indexed in the game, ours strength-reduces to `add edi,4` (rowSprites[i] as in ABFAC is untried here); tried w56a: size/pivot declared before the colour block (370), `pitch` loaded before the width stores (389); earlier: the roster-entry half (calls, branch layout, AddEntry call/expand split) agrees with the game; left: byte-local frame offsets (-0xC), the final m_numEntries increment through a register, and the inlined list-widget Setup block (hoisted constant loads and store order of the widget fields, SetImage expanded with folded size*pivot through CVec2 stack temps); tried: inline AddEntry (fixed the repeated mov eax,edi), invited/blocked order, StoreEntryHere + shared increment, GetBuddyState real-body stand-in)
// Rebuilds the roster list for the buddy named m_name: which actions apply to it (invite, block,
// join, ...) become entries, then the list widget (g_widgetMgr+0xC8C) is set up over them.
void COnlineScreen3ABF94::Func_95510(bool arg)
{
    if (g_widgetMgr.m_w0D80.m_active) {
        CFeWidget *prompt = &g_widgetMgr.m_w0D80;
        prompt->Release();
    }
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);

    bool online, invited, blocked, inGame, pending;
    BuddyRosterT *entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry == 0)
        online = false;
    else
        online = BuddyRosterIsMuted(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry == 0)
        invited = false;
    else
        invited = BuddyRosterAskedUs(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry == 0)
        blocked = false;
    else
        blocked = BuddyRosterIsAsked(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry == 0)
        inGame = false;
    else
        inGame = BuddyRosterIsTemp(entry) == 1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry == 0)
        pending = false;
    else
        pending = BuddyRosterIsFriend(entry) == 1;
    int state;
    g_buddyClient.GetBuddyState(m_name, &state);

    bool canA = false;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry) {
        unsigned flags = BuddyRosterClearFlags(entry);
        if ((flags & 0x400000) && !(flags & 8))
            canA = true;
    }
    bool canB = false;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry) {
        unsigned flags = BuddyRosterClearFlags(entry);
        if ((flags & 0x20000) && !(flags & 8))
            canB = true;
    }
    bool joinable;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry)
        joinable = BuddyRosterIsJoinable(entry) != 0;
    bool kindIs1;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry == 0)
        kindIs1 = false;
    else
        kindIs1 = BuddyRosterKind(entry) == 1;

    m_numEntries = 0;
    entry = BuddyApiFind(g_buddyClient.m_ref, m_name);
    if (entry) {
        if (BuddyRosterMsgCount(entry) > 0)
            AddEntryHere(this, 0x1D, 2);
    }
    if (kindIs1) {
        StoreEntryHere(this, 0x1E, 0x10);
    } else {
        if (invited) {
            AddEntryHere(this, 0x22, 0xC);
            AddEntryHere(this, 0x23, 0xD);
            AddEntryHere(this, 0x24, 0xE);
        } else if (blocked) {
            AddEntryHere(this, 0x25, 0xB);
        } else if (inGame) {
            AddEntry(0x4E, 0xF, false);
            AddEntry(0x1E, 0x10, false);
        } else if (!pending && arg) {
            AddEntry(0x4E, 0xF, false);
        } else {
            AddEntry(0x1E, 6, false);
            if (canA) {
                AddEntry(0x9C, 8, false);
                AddEntry(0x9D, 9, false);
            }
            if (canB) {
                AddEntry(0xA1, 10, false);
            } else if (state == 1 && g_netSession.m_lobby.GetFreeSlots() > 0) {
                AddEntry(0x91, 7, false);
            }
            AddEntry(0x1C, 1, false);
        }
        if (state == 1 && joinable)
            AddEntryHere(this, 0x1B, 0);
        AddEntryHere(this, 0x4F, 3);
        if (!online)
            StoreEntryHere(this, 0x1F, 4);
        else
            StoreEntryHere(this, 0xC2A, 5);
    }
    int total = m_numEntries + 1;
    m_numEntries = total;
    CFeListPos *list = (CFeListPos *)&m_pos;
    list->pos = 0;
    list->count = (unsigned short)total;

    CB3ScrollVSelectComponent *w = &g_widgetMgr.m_w0C8C;
    if (w->m_active)
        w->Func_E3980();
    int tex = g_feFade.m_texDict.m_textureId;
    w->m_active = true;
    float width = krMenuPageRightEdge - 30.0f - 64.0f;
    w->m_0B = false;
    int layer = w->m_layer;
    int rowLayer = layer + 1;
    w->Raw<float>(0x50) = width;
    w->Raw<float>(0x48) = krOnlineDownArrowAnchorX;
    w->Raw<float>(0x44) = krLobbyLabelPivotX;
    w->Raw<float>(0x4C) = 0.5f;
    w->Raw<char>(0x58) = 5;
    w->Raw<void *>(0x10) = m_entries;
    w->Raw<CFeListPos *>(0xC) = list;
    w->Raw<bool>(0x5A) = false;
    w->Raw<char>(0x59) = 2;
    w->Raw<int>(0x3C) = -1;
    w->Raw<float>(0x40) = krScrollLobbyAnchorY - krRowPitch * 2.0f;
    w->Raw<float>(0x54) = -1.0f;
    CFeSpriteDef **rowSprites = &w->Raw<CFeSpriteDef *>(0x14);
    for (int i = 0; i < w->Raw<char>(0x58); i++) {
        rowSprites[i] = g_feFade.m_texDict.Alloc(tex, rowLayer);
        w->Func_E3140(i);
    }
    w->Raw<CFeSpriteDef *>(0x30) = g_feFade.m_texDict.Alloc(tex, layer);
    w->Raw<CFeSpriteDef *>(0x34) = g_feFade.m_texDict.Alloc(tex, layer);
    CVec4 colour;
    float y = (float)(w->Raw<char>(0x58) - 1) * krRowPitch * 0.0f + w->Raw<float>(0x40) - krVSelectScrollArrowOffset;
    colour = g_feFade.colour;
    if (w->Raw<CFeListPos *>(0xC)->pos == 0)
        colour = g_feFade.m_highlight;
    SetImageHere((CFeSprite *)w->Raw<CFeSpriteDef *>(0x30), CVec2(w->Raw<float>(0x48), y), CVec2(0.5f, 0.5f),
                 CVec2(17.0f, 9.0f), &colour, g_feArrowTexture[0], &g_iconRects[13].uv0, &g_iconRects[13].uv1, 0);
    CVec4 colour2;
    colour2 = g_feFade.colour;
    // The down arrow sits below the last row: no `* 0.0f` here (0x95C99: mulss pitch; addss [+0x40]; addss [0x57190C]).
    float y2 = (float)(w->Raw<char>(0x58) - 1) * krRowPitch + w->Raw<float>(0x40);
    y2 += krVSelectScrollArrowOffset;
    if (w->Raw<CFeListPos *>(0xC)->pos == w->Raw<CFeListPos *>(0xC)->count - 1)
        colour2 = g_feFade.m_highlight;
    SetImageHere((CFeSprite *)w->Raw<CFeSpriteDef *>(0x34), CVec2(w->Raw<float>(0x48), y2), CVec2(0.5f, 0.5f),
                 CVec2(17.0f, 9.0f), &colour2, g_feArrowTexture[0], &g_iconRects[14].uv0, &g_iconRects[14].uv1, 0);
    w->Raw<CFeSpriteDef *>(0x38) = g_feFade.m_texDict.Alloc(tex, layer);
    SlideBarHere(w, 0.0f);
}

// FUNCTION: 0x00095e60 ?LobbyPromptCb6@@YAX_NPAX@Z
void LobbyPromptCb6(bool ok, void *user)
{
    if (ok) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x93], 0, false);
    } else {
        g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x94], 0, false);
    }
}

// FUNCTION: 0x00095ee0 ?PollDialog14@COnlineScreen3ABF94@@
void COnlineScreen3ABF94::PollDialog14()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 1) {
        g_widgetMgr.m_w0E70.Func_CCC90();
        EnterBrowse();
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====
