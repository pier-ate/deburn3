// Stand-ins for the callees of 0x7EC80 CB3MyBurnoutProfileRenamePage::Update (the name-entry page menu): the menu input
// queries as real bodies (MenuAccept: this=ESI; the others this=EDX; player=AL), the widget page
// selectors (this=EAX, call out) and the sound cues (this=EAX).
#include "frontend/online/lobbypage.h"
#include "common/conv.h"
#include "common/pin.h"
#include "../../../src/input/menuinput.cpp"
#include "../../../src/app/padcombo.cpp"
static void (*volatile g_pgClob)();
static volatile int g_pgSink[16];

void CB3OnScreenKeyboardComponent::SelectCapsLock() { g_pgSink[0] = (int)this; g_pgClob(); }
void CB3OnScreenKeyboardComponent::SelectSymbols() { g_pgSink[11] = (int)this; g_pgClob(); }
void CB3OnScreenKeyboardComponent::SelectAccents() { g_pgSink[1] = (int)this; g_pgClob(); }
void CB3OnScreenKeyboardComponent::SelectShift() { g_pgSink[2] = (int)this; g_pgClob(); }
void CB3OnScreenKeyboardComponent::SelectNextLeft() { g_pgSink[3] = (int)this; g_pgClob(); }
void CB3OnScreenKeyboardComponent::SelectNextRight() { g_pgSink[4] = (int)this; g_pgClob(); }
void CB3OnScreenKeyboardComponent::SelectNextUp() { g_pgSink[5] = (int)this; g_pgClob(); }
void CB3OnScreenKeyboardComponent::SelectNextDown() { g_pgSink[6] = (int)this; g_pgClob(); }
// 0xCF2E0: this=EAX, type and index on the stack, ret 8.
void CB3OnScreenKeyboardComponent::PressKey(CFeIdPair page)
{
    CONV_STACK(page);
    g_pgSink[7] = (int)this;
    g_pgClob();
    g_pgSink[8] = page.type + page.index;
}
void CSfxPlayer::PlayKbMove() { g_pgSink[9] = (int)this; g_pgClob(); }
void CSfxPlayer::PlayKbSelect() { g_pgSink[10] = (int)this; g_pgClob(); }
void CSfxPlayer::PlayKbDelete() { g_pgSink[12] = (int)this; g_pgClob(); }
