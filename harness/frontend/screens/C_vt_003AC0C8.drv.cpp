// Harness driver for src/frontend/screens/C_vt_003AC0C8.cpp.
#define SS_R7B
#define SS_GLOBALS
#define SS_FADE
#define SS_PLAY
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_F0EA0
#include "screen_standins.h"
#include "core/textbank.h"

volatile float g_timeNow;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_feCurrentScreen
void *volatile g_c0c8Escape[] = { &g_textBank, &g_feFlag_55927F, &g_feScreenPhase, &g_feScreenTimer };

// 0xB9620: this and mode on the stack, ret 8 (an aligned callee of Activate).
bool CB3BackgroundComponent::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_ssClob();
    m_style = (char)mode;
    return true;
}

void C_vt_003AC0C8::Slot1() {}
C_vt_003AC0C8 g_screen;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_screen.Activate();                    // 0x6974B (mov eax,0x55ABC4)
    CScreen *s = &g_screen;
    s->Slot0();
}
