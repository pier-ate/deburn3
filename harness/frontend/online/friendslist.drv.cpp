// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/online/friendslist.cpp.
#include "frontend/online/friendslist.h"
#define FE_STANDIN_PLAY
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#define ONL_ALIGNED_CALLEE
#define ONL_FAITHFUL_W                  // esc97: the game's classes (CCC90 not W, SetPromptTexts W)
#define ONL_WIDGETMGR
#define ONL_PROMPTTEXTS
#define ONL_CDDD0
#define ONL_POLL
#define ONL_CCC90
#define ONL_ESCAPE_SCREEN_GLOBALS
#define ONL_A7D50
#define ONL_REL_AB5D8
#include "online_standins.h"
#include "common/align.h"

// These sit inside widgets whose addresses escape (recipe 7).
void *volatile g_lstEscape[] = { &g_widgetMgr.m_buddyDisplay.Raw<int>(0xE74), &g_widgetMgr.m_buddyDisplay.Raw<struct CFeSpriteDef *>(0xE7C), &g_widgetMgr.m_buddyDisplay.Raw<bool>(0xE84), &g_buddyClient };

static void (*volatile g_brClob)();
// 0x141440 CSfxPlayer::PlaySelect: this=EAX, calls out.
void CSfxPlayer::PlaySelect() { g_feSink[5] = m_inGame; g_brClob(); }
void CB3OnlineBuddiesMenuPage::Release() {}
CB3OnlineBuddiesMenuPage g_screen;
CB3OnlineBuddiesMenuPage *volatile g_scrPtr = &g_screen;
// The callbacks' addresses are taken by the lobby code (cdecl), which runs in aligned mode (R7c): take them in
// an aligned-entry helper, not in a static initialiser.

void AlignedCaller(int n)
{
    ONL_ALIGNED_FRAME();
    g_screen.AddEntry(0x4e, 0xf, false);
    g_screen.EnterBrowse();
    g_screen.PollJoinMessage();
    g_screen.PollMessageKeyboard();
    g_screen.PollMailSent();
    g_screen.PollUnmutePrompt();
    g_screen.PollBlockMailPrompt();
    g_screen.PollInsertDisc();
    g_screen.PollFriendSearch();
    g_screen.OnKeyboardCancel();
}
void AlignedCaller2(int n)
{
    ONL_ALIGNED_FRAME();
    g_widgetMgr.m_onScreenKeyboard.Show(true, n);        // other callers of the aligned callees
    g_widgetMgr.m_messageBox.DoRelease();
    FeSetPrompt(3, g_textBank->strings[n], 0, true);
    g_screen.AddEntry(0x1e, 6, false);
    g_screen.EnterBrowse();
    g_screen.OnKeyboardCancel();
    g_screen.PollJoinMessage();
}
__declspec(noinline) void PlainCaller()
{
    CB3OnlineBuddiesMenuPage *s = g_scrPtr;
    s->PollFriendMenu();
    s->OnKeyboardDone();
    g_brClob();
    s->AddEntry(1, 2, true);
}
// The game reaches the prompt states from Slot0 0x923F0's switch (`mov ebx,ebp; call` in tail position), a realigning
// virtual (not AE). A caller with an aligned entry (AE) re-homes their EBX `this` on the stack (`push ebx;
// mov ebx,[esp+0xc]`, ret 4; R7d), so this helper and HarnessEntry stay free of aligned locals (esc29).
__declspec(noinline) void PromptCaller()
{
    ALIGN_PROVIDER();
    CB3OnlineBuddiesMenuPage *s = g_scrPtr;
    switch (s->m_state) {
    case 0xe: s->PollRevokePrompt(); break;
    case 0xf: s->PollAcceptPrompt(); break;
    case 0x10: s->PollRejectPrompt(); break;
    case 0x11: s->PollBlockPrompt(); break;
    case 0x12: s->PollRosterList(); break;
    case 0x13: s->PollRemovePrompt(); break;
    }
}
// The aligned frame lives in its own helper: an aligned HarnessEntry made every helper it calls, even through
// ALIGN_UNTRUSTED_CALL's function pointer (R7c: the address is taken in aligned code), an AE caller.
__declspec(noinline) void AlignedHelper(int n)
{
    ONL_ALIGNED_FRAME();
    ALIGN_PROVIDER();
    AlignedCaller(n);
    AlignedCaller2(n);
}
// 0x6C965 and three more flow sites: `mov eax, g_screen; call 0x921A0`, no aligned frame.
__declspec(noinline) bool ActivateCaller()
{
    return g_scrPtr->Activate();
}
PIN_FUNC(LobbyGameInfoCb);          // 0x95190: no direct callers (registered by address)
extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    ActivateCaller();
    ALIGN_UNTRUSTED_CALL(PlainCaller());
    PromptCaller();
    AlignedHelper(n);
    ALIGN_TAKE((g_alignTaken = (void *)&LobbyBlockMailDone, g_alignTaken = (void *)&LobbyUnmuteDone,
                g_alignTaken = (void *)&LobbyAcceptDone, g_alignTaken = (void *)&LobbyRejectDone,
                g_alignTaken = (void *)&LobbyBlockDone, g_alignTaken = (void *)&LobbyInviteDone,
                g_alignTaken = (void *)&LobbyRemoveDone, g_alignTaken = (void *)&LobbyFindDone, g_alignTaken = (void *)&LobbyAskDone));
}
