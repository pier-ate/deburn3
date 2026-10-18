// Stand-ins for 0x938C0's callees: the 0xF40 widget's page selectors (this=EAX, call out), CF2E0 (type and
// index on the stack, ret 8) and the sound cues (this=EAX).
#include "frontend/online/screens_C_vt_003ABF94.h"
#include "common/conv.h"
#include "common/pin.h"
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
