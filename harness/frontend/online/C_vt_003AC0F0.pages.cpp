// Stand-ins for the page menu's callees (0xABB90): the widget page selectors (this=EAX, call out)
// and the sound cues (this=EAX). Same shapes as C_vt_003ABF34.pages.cpp, plus SelectPage3.
#include "frontend/online/screens_C_vt_003ABF34.h"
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
