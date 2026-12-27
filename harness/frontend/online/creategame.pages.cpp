// Stand-ins for 0x98680's callees: the 0xF40 widget's page selectors (this=EAX, call out), CF2E0 (type and
// index on the stack, ret 8) and the sound cues (this=EAX).
#include "frontend/online/creategame.h"
#include "common/conv.h"
#include "common/pin.h"
static void (*volatile g_pqClob)();
static volatile int g_pqSink[16];

void CB3OnScreenKeyboardComponent::SelectCapsLock() { g_pqSink[0] = (int)this; g_pqClob(); }
void CB3OnScreenKeyboardComponent::SelectSymbols() { g_pqSink[11] = (int)this; g_pqClob(); }
void CB3OnScreenKeyboardComponent::SelectAccents() { g_pqSink[1] = (int)this; g_pqClob(); }
void CB3OnScreenKeyboardComponent::SelectShift() { g_pqSink[2] = (int)this; g_pqClob(); }
void CB3OnScreenKeyboardComponent::SelectNextLeft() { g_pqSink[3] = (int)this; g_pqClob(); }
void CB3OnScreenKeyboardComponent::SelectNextRight() { g_pqSink[4] = (int)this; g_pqClob(); }
void CB3OnScreenKeyboardComponent::SelectNextUp() { g_pqSink[5] = (int)this; g_pqClob(); }
void CB3OnScreenKeyboardComponent::SelectNextDown() { g_pqSink[6] = (int)this; g_pqClob(); }
void CB3OnScreenKeyboardComponent::PressKey(CFeIdPair page)
{
    CONV_STACK(page);
    g_pqSink[7] = (int)this;
    g_pqClob();
    g_pqSink[8] = page.type + page.index;
}
void CSfxPlayer::PlayKbMove() { g_pqSink[9] = (int)this; g_pqClob(); }
void CSfxPlayer::PlayKbSelect() { g_pqSink[10] = (int)this; g_pqClob(); }
void CSfxPlayer::PlayKbDelete() { g_pqSink[12] = (int)this; g_pqClob(); }
// CInput menu queries for 0x98680: the real bodies (matching callees in game_001/input/menuinput).
#include "game/raceobj.h"
#include "../../../src/input/menuinput.cpp"
bool CPad::IsComboHeld() { g_pqClob(); return g_pqSink[13] != 0; }
