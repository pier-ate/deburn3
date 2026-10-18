// Harness driver for src/fx/fxcrashend.cpp (0x17BBC0, mvploop77).
#include "fx/fxtypes.h"
#include "score/combo.h"

static void (*volatile g_opaque)();
static volatile int g_sink;

// 0x199E10 stand-in: this=ECX, event=EAX (the game tail-jumps to it with both set).
__declspec(noinline) void CScoreCombo::ScoreEvent(int event)
{
    g_sink = event;
    g_sink <<= (int)this;
    g_opaque();
}

void Func_17BBC0(char *fx);

char g_effectsManager[0x400];
void *volatile harness_escape[] = { g_effectsManager };

// 0x17AFFD: mov ecx, edi; movss [edi+0x124], xmm0; call 0x17BBC0 (fx kept in EDI across it).
extern "C" __declspec(dllexport) void HarnessEntry(char *fx)
{
    fx[0x11A] = 0;
    Func_17BBC0(fx);
    g_sink = fx[0x140];
}
