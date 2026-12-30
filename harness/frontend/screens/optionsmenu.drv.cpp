// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/screens/optionsmenu.cpp.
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

// esc312: re-escaped g_frontEndShared.m_screen (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_c0c8Escape[] = { &g_textBank, &g_frontEndShared.m_startFlag, &g_frontEndShared.m_phase, &g_frontEndShared.m_timer, &g_frontEndShared.m_screen };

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

void CB3MyBurnoutSettingsPage::Release() {}
CB3MyBurnoutSettingsPage g_screen;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_screen.Activate();                    // 0x6974B (mov eax,0x55ABC4)
    CScreen *s = &g_screen;
    s->Update();
}
