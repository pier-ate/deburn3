// Widget / sound stand-ins for CB3OnlineSignInPage::Activate (0xB3020), taken from the shared
// screen stand-ins (conventions from convprobe on the original).
#define SS_FADE
#define SS_PLAY
#define SS_OPEN
#define SS_SETTEXT
#define SS_SETPROMPT
#define SS_REFRESH
#define SS_D4700
#define SS_CA090
#define SS_CA090_HELPEBX        // esc143: this=EAX, help=EBX as the game (with Activate called unaligned)
#define SS_R7B
#include "core/inobject.h"
#include "../screens/screen_standins.h"
#include "frontend/online/boardinput.h"

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
void *volatile g_b34WEsc[] = { &g_frontEndShared.m_strings.m_next, &g_singleHelp };
// 0xC97F0 CB3HeadingComponent::Release (slot 1, called directly): this=ECX.
void CB3HeadingComponent::Release() { ((CSsPinned *)this)->Touch(); }
void CB3HeadingComponent::UpdateFrame(int arg) { g_ssSink[1] = arg; }
// NOTE: the shared SetHelp stand-in (SS_CA090) takes help in EDI and three stack words; the original is this=EAX, help=EBX
// with two stack words (convprobe DIFF). Not solved (p49_hot ran out of budget). sv85_08: an own copy with the
// gamebrowser.activate.cpp shape (x/y locals in ESI/EDI) re-homed help on the stack (`push ebx; mov ebx,[esp+8]`,
// R7d: Activate is called from the aligned AlignedHelper in the driver), score 70 -> 77; reverted.
// esc143: solved: SS_CA090_HELPEBX + Activate called from HarnessEntry (unaligned) + esc141's help-text local
// in the source: 0xB3020 MATCH (each of the three alone or in pairs: 31-64).
