// Stand-ins for 0x98680's callees: the 0xF40 widget's page selectors (this=EAX, call out), CF2E0 (type and
// index on the stack, ret 8) and the sound cues (this=EAX).
#include "frontend/online/screens_C_vt_003ABE54.h"
#include "common/conv.h"
#include "common/pin.h"
static void (*volatile g_pqClob)();
static volatile int g_pqSink[16];

void CB3OnScreenKeyboardComponent::SelectPage2() { g_pqSink[0] = (int)this; g_pqClob(); }
void CB3OnScreenKeyboardComponent::SelectPage3() { g_pqSink[11] = (int)this; g_pqClob(); }
void CB3OnScreenKeyboardComponent::SelectPage4() { g_pqSink[1] = (int)this; g_pqClob(); }
void CB3OnScreenKeyboardComponent::Func_CDF80() { g_pqSink[2] = (int)this; g_pqClob(); }
void CB3OnScreenKeyboardComponent::Func_CE080() { g_pqSink[3] = (int)this; g_pqClob(); }
void CB3OnScreenKeyboardComponent::Func_CE140() { g_pqSink[4] = (int)this; g_pqClob(); }
void CB3OnScreenKeyboardComponent::Func_CE200() { g_pqSink[5] = (int)this; g_pqClob(); }
void CB3OnScreenKeyboardComponent::Func_CE250() { g_pqSink[6] = (int)this; g_pqClob(); }
void CB3OnScreenKeyboardComponent::Func_CF2E0(int type, int index)
{
    CONV_STACK(type);
    CONV_STACK(index);
    g_pqSink[7] = (int)this;
    g_pqClob();
    g_pqSink[8] = type + index;
}
void CSfxPlayer::PlayKbMove() { g_pqSink[9] = (int)this; g_pqClob(); }
void CSfxPlayer::PlayKbSelect() { g_pqSink[10] = (int)this; g_pqClob(); }
void CSfxPlayer::PlayKbDelete() { g_pqSink[12] = (int)this; g_pqClob(); }
// CInput menu queries for 0x98680: the real bodies (matching callees in game_001/game_002).
#include "game/raceobj.h"
#include "../../../src/game/game_002.cpp"
#include "../../../src/game/game_001.cpp"
volatile float g_timeNow;
bool CPad::IsComboHeld() { g_pqClob(); return g_pqSink[13] != 0; }
