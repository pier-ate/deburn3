// HARNESS-LINK: /FORCE:UNRESOLVED
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
// Harness driver for src/frontend/online/lobbyroom.cpp.
#include "frontend/online/lobbyroom.h"
#include "cg1/unicode.h"
#define FE_STANDIN_PLAY
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#define ONL_ALIGNED_CALLEE
#define ONL_FAITHFUL_W                  // esc97: the game's classes (CCC90 not W, SetPromptTexts W)
#define ONL_LIST_NEXT
#define ONL_WIDGETMGR
#define ONL_WIDGETS
#define ONL_SETUP_F0EA0
#define ONL_REL_AB558
#define ONL_REL_AB4A8
#define ONL_REL_AB5D8
#define ONL_POLL
#define ONL_CDDD0
#define ONL_A7D50
#define ONL_CCC90
#define ONL_PROMPTTEXTS
#define ONL_FEFREE
#define ONL_LOBBY
#define ONL_BUDDY
// WStrFormat: real body in lobbyroom.wstring.cpp (esc50)
#define ONL_LEAVEGAME
#define ONL_MOVETOLOBBY
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"
#include "render/graphicsmgr.h"
void *volatile g_onlEscape6[] = { &g_graphicsManager.m_fontSmall };   // the game sets it when it loads the fonts (dds1, from ddc)
#include "common/align.h"

// ---- 0xA6EE0 / 0xA9120 callees ----
#include "frontend/online/boardinput.h"
#include "frontend/online/lobbypage.h"
#include "frontend/chatdisplay.h"
void *volatile g_onlEscape5[] = { &g_frontEndShared.m_strings.m_next };
// 0xA86D0 is the real body in src/frontend/online/lobbyroom.cpp (p465_mix); its callbacks and font:
struct CFeStyledCell;
void DrawFeCellFitB(const CVec2 *, const CVec2 *, unsigned short *, const struct CFeIconXform *, CFeStyledCell *) { g_onlClob(); }
// esc330: the two had identical bodies, so both callback pointers were one folded address (tools/foldaudit.py).
static volatile int g_onlCellSink;
void FeGetCellTextSize(CVec2 *, int n, CFeStyledCell *) { g_onlCellSink = n; g_onlClob(); }
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
// 0xC1970: this=EAX, mode on the stack, ret 4 (tail jump).
void CB3ChatDisplayComponent::Prepare(int mode) { CONV_STACK(mode); g_onlSink[15] = m_layer + mode; g_onlClob(); }
// 0xCD7F0: this=ECX (kept), calls out.
bool CB3OnScreenKeyboardComponent::Prepare() { ONL_ALIGNED_FRAME(); ((COnlPinned *)this)->Touch(); g_onlSink[16] = 1; return true; }
// 0x9F790: the lobby's buddy callback (its address is stored).
bool ChatMessageCallback(const char *volatile tag, const char *name) { g_onlSink[23] = (int)tag + (int)name; g_onlClob(); return true; }
// The 0xF40 widget's page selectors (this=EAX, call out), CF2E0 (type and index on the stack, ret 8)
// and the sound cues (this=EAX).
void CB3OnScreenKeyboardComponent::PressCapsLock() { g_onlSink[24] = (int)this; g_onlClob(); }
void CB3OnScreenKeyboardComponent::PressSymbols() { g_onlSink[25] = (int)this; g_onlClob(); }
void CB3OnScreenKeyboardComponent::PressAccents() { g_onlSink[28] = (int)this; g_onlClob(); }
void CB3OnScreenKeyboardComponent::PressShift() { g_onlSink[29] = (int)this; g_onlClob(); }
void CB3OnScreenKeyboardComponent::SelectNextLeft() { g_onlSink[0] = (int)this; g_onlClob(); }
void CB3OnScreenKeyboardComponent::SelectNextRight() { g_onlSink[1] = (int)this; g_onlClob(); }
void CB3OnScreenKeyboardComponent::SelectNextUp() { g_onlSink[2] = (int)this; g_onlClob(); }
void CB3OnScreenKeyboardComponent::SelectNextDown() { g_onlSink[3] = (int)this; g_onlClob(); }
void CB3OnScreenKeyboardComponent::PressKey(CFeIdPair page)
{
    CONV_STACK(page);
    g_onlSink[4] = (int)this;
    g_onlClob();
    g_onlSink[5] = page.row + page.column;
}
void CSfxPlayer::PlayKbMove() { g_onlSink[6] = (int)this; g_onlClob(); }
void CSfxPlayer::PlayKbSelect() { g_onlSink[7] = (int)this; g_onlClob(); }

void CB3OnlineOpenLobbyPage::Release() {}    // 0x20CD0, the shared empty function
CB3OnlineOpenLobbyPage g_onlVtable;        // (b6x) g_lobbyRoomScreen is a place in g_screenMgr now: this one keeps the class's vtable alive
void *volatile g_onlEscape4[] = { &g_widgetMgr.m_tableSelect.Raw<void *>(0x14) };

// Callees in this TU that are not decompiled yet.
// 0xA71E0, 0xA8F80: this=EAX, calls out (0xA7A00 and 0xA76D0 are real now).
// 0xA7410: this on the stack (ret 4).
// 0x1BD5F0 CLobbyClient::MoveToLobby: this=ESI (kept), calls out.
int CLobbyClient::MoveToLobby() { g_onlClob(); g_onlSink[13] = m_loginState; return m_busy; }
// 0x141440 CSfxPlayer::PlaySelect (this=EAX): the real body.
void CSfxPlayer::PlaySelect()
{
    if (!m_selectStarted) {
        m_selectStarted = true;
        if (m_inGame)
            Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
        else
            Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
    }
}

// Callbacks are passed to the lobby API by address.
typedef bool (*PFN_NameCb)(const char *, int, int, int, int, int, int, int, CB3OnlineOpenLobbyPage *);
typedef bool (*PFN_RowCb)(const char *, int, bool, int, int, int, int, int, CB3OnlineOpenLobbyPage *);
PFN_NameCb volatile g_pinNameCb = &OnlineMenuNameCallback;
PFN_RowCb volatile g_pinRowCb = &OnlineMenuRowCallback;
void (*volatile g_pinCloseMenuWidget)() = &CloseMenuWidget;
void (*volatile g_pinCloseEntry)() = &ClosePlayerList;

// Callers with aligned frames (the real callees hold aligned locals: SetPromptTexts, D4700; the
// recipe is wave3-frontend-2 rule 4).
void AlignedCaller(int n)
{
    ONL_ALIGNED_FRAME();
    CB3OnlineOpenLobbyPage *menu = &g_lobbyRoomScreen;
    menu->PollFriendPrompt();
    menu->PollMailSentPrompt();
    menu->StartChat();
    menu->PollLobbyRequest();
}
void AlignedCaller2(int n)
{
    ONL_ALIGNED_FRAME();
    CB3OnlineOpenLobbyPage *menu = &g_lobbyRoomScreen;
    g_widgetMgr.m_prompts.Prepare((unsigned)n, 3);
    FeSetPrompt(2, g_textBank->strings[n], 0, false);       // another of SetPromptTexts's callers
    menu->PollFriendPrompt();
    menu->PollMailSentPrompt();
    menu->StartChat();
    menu->PollLobbyRequest();
}

extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    ONL_ALIGNED_FRAME();
    AlignedCaller(n);
    AlignedCaller2(n);
    CB3OnlineOpenLobbyPage *menu = &g_lobbyRoomScreen;
    CScreen *s = menu;
    s->Update();
    menu->ResetMenu();
    menu->LeaveKeyboard();
    menu->OnKeyboardDone();
    menu->UpdateMenu();
    menu->ShowPlayerMenu();
    menu->UpdateSendingMail();         // 0xA718D (Update state 5)
    // The lobby code takes the callbacks' addresses in aligned mode (R7c).
    ALIGN_TAKE((g_alignTaken = (void *)&LobbyAddUserCallback, g_alignTaken = (void *)&LobbyBanBuddyCallback));
}

// Other game callers of WStrFormat (0x2C0B8 style, as in wstring.drv.cpp) pass real %1..%4
// args; without them LTCG folds the constant args of Open's call and arg4 leaves EBX (esc50).
static const UTF16 *volatile g_wfText[6];
static UTF16 g_wfBuf[2][8];
static volatile int g_wfSink;
extern "C" __declspec(dllexport) void HarnessFormat(UTF16 *dst, const UTF16 *fmt, const UTF16 *a)
{
    WStrFormat(dst, fmt, g_wfText[0], a, 0, 0);
    WStrFormat(g_wfBuf[0], fmt, a, 0, 0, 0);
    g_wfSink += *WStrFormat(g_wfBuf[1], g_wfText[1], g_wfText[2], g_wfText[3], g_wfText[4], g_wfText[5]);
}

// 0x6EF64 / 0x6F0D8: Open is called from here, outside HarnessEntry's CVec2 frame. An aligned
// (CVec2) local anywhere above WStrFormat in the call tree re-homes its EBX arg4 to the stack,
// and then Open loses its constant-zero EBX (esc50, lab build/agent_esc50/lab5.cpp).
extern "C" __declspec(dllexport) void HarnessOpen()
{
    ALIGN_PROVIDER();
    g_lobbyRoomScreen.Open();
}
