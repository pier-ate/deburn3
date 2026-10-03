// Harness driver for src/frontend/screens/C_vt_003ABE4C.cpp.
#define SS_R7B
#define SS_GLOBALS
#define SS_SETTEXT
#define SS_REFRESH
#include "screen_standins.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "game/savegame.h"

SGameOptions g_options;
unsigned short *g_feTextHeap;
void *volatile g_p19Escape[] = { &g_options, &g_feTextHeap };

// Every callee of the original is an aligned (NEED) callee.
void CFeFade::Reset() { ALIGN_NEED(); char *data = (char *)this; data[0] = 0; data[1] = 0; g_ssClob(); }
bool C_vt_003AB4F0::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_ssClob();
    m_style = (char)mode;
    return true;
}
// 0x709E0: this=EAX.
void C_vt_003ABE4C::Func_709E0() { ALIGN_NEED(); g_ssSink[0] = (int)this; g_ssClob(); }

void C_vt_003ABE4C::Slot0() {}
void C_vt_003ABE4C::Slot1() {}
C_vt_003ABE4C g_screen;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    ALIGN_PROVIDER();               // the caller (0x64580) has an `and esp,-8` frame
    g_screen.Activate();            // 0x64894: this=ESI
}
