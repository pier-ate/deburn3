// Harness driver for src/hud/hud_013.cpp (speed accessor).
#include "hud/racestate.h"
#include "hud/hud013widget.h"
#include "common/conv.h"

CPlayerCar g_cars[2];
CPlayerCar *volatile g_carPtr = &g_cars[0];
float g_out;
static void (*volatile g_fp)();
int g_sink13;
void __stdcall Func_58F80(CHudWidget3AB3C8 *w) { CONV_STACK(w); g_sink13 = (int)w; g_fp(); }
CHudWidget3AB3C8 g_w13;                  // keeps the vtable (Update) alive

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    // 0x16CE12: the car pointer in EAX, the result in XMM0.
    g_out = g_carPtr->GetSpeed() * 4.0f;
}

// Base-class virtuals the vtable references (0x4E1B0 / 0x4E2F0).
void CHudWidget::SetFade(float t, bool fadeIn, int a, int b) { CONV_STACK(t); CONV_STACK(a); g_sink13 = (int)t + a + b + fadeIn; }
void CHudWidget::Slot2(bool on, int state, int prev) { CONV_STACK(on); CONV_STACK(state); CONV_STACK(prev); g_sink13 = state + prev + on; }
