// Stand-ins for the callees of 0x7EC80 C_vt_003AC09C::Slot0 (the name-entry page menu): the menu input
// queries as real bodies (MenuAccept: this=ESI; the others this=EDX; player=AL), the widget page
// selectors (this=EAX, call out) and the sound cues (this=EAX).
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "common/conv.h"
#include "common/pin.h"
#include "../../../src/game/game_001.cpp"
#include "../../../src/game/game_002.cpp"
#include "../../../src/app/app_006.cpp"
float volatile g_timeNow;
static void (*volatile g_pgClob)();
static volatile int g_pgSink[16];

void CB3OnScreenKeyboardComponent::SelectPage2() { g_pgSink[0] = (int)this; g_pgClob(); }
void CB3OnScreenKeyboardComponent::SelectPage3() { g_pgSink[11] = (int)this; g_pgClob(); }
void CB3OnScreenKeyboardComponent::SelectPage4() { g_pgSink[1] = (int)this; g_pgClob(); }
void CB3OnScreenKeyboardComponent::Func_CDF80() { g_pgSink[2] = (int)this; g_pgClob(); }
void CB3OnScreenKeyboardComponent::Func_CE080() { g_pgSink[3] = (int)this; g_pgClob(); }
void CB3OnScreenKeyboardComponent::Func_CE140() { g_pgSink[4] = (int)this; g_pgClob(); }
void CB3OnScreenKeyboardComponent::Func_CE200() { g_pgSink[5] = (int)this; g_pgClob(); }
void CB3OnScreenKeyboardComponent::Func_CE250() { g_pgSink[6] = (int)this; g_pgClob(); }
// 0xCF2E0: this=EAX, type and index on the stack, ret 8.
void CB3OnScreenKeyboardComponent::Func_CF2E0(int type, int index)
{
    CONV_STACK(type);
    CONV_STACK(index);
    g_pgSink[7] = (int)this;
    g_pgClob();
    g_pgSink[8] = type + index;
}
void CSfxPlayer::PlayKbMove() { g_pgSink[9] = (int)this; g_pgClob(); }
void CSfxPlayer::PlayKbSelect() { g_pgSink[10] = (int)this; g_pgClob(); }
void CSfxPlayer::PlayKbDelete() { g_pgSink[12] = (int)this; g_pgClob(); }
