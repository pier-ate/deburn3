// Harness driver for src/frontend/screens/screens_005.cpp (0x72A30 Func_72A30).
#define SS_GLOBALS
#define SS_FADE
#define SS_R7B
#define SS_REFRESH
#define SS_D4700
#include "screen_standins.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "frontend/C_vt_003AB4C0.h"
#include "core/textbank.h"

bool __stdcall Func_72A30(void *screen);

CSnapSession *g_session;
void *volatile g_s005Esc[] = { &g_session, &g_game.crashSetup2P, &g_feFlag_55927D };   // the flag is written by other screens too

static CVec4 *volatile g_s005Align16;
// 0xB9C30 / 0xBA100 CB3BackgroundComponent::Start / Update (this=ESI); Start holds a 16-aligned local.
void CB3BackgroundComponent::Start(int mode)
{
    CONV_STACK(mode);
    CVec4 v16; g_s005Align16 = &v16;
    g_ssClob();
    m_style = (char)mode;
    m_fade = 1.0f;
}
void CB3BackgroundComponent::Update()
{
    SS_NEED();
    g_ssClob();
    m_fade += m_fadeTime;
    m_fadeTime = 2.0f;
}
// 0xCA3A0 CB3HelpBarComponent::Func_CA3A0: this=EBX, two stack arguments (ret 8), holds a 16-aligned local.
bool CB3HelpBarComponent::Func_CA3A0(const unsigned short *text, const unsigned short *text2)
{
    CONV_STACK(text);
    CONV_STACK(text2);
    CVec4 v16; g_s005Align16 = &v16;
    int x = g_ssSink[5] + 1;            // esc188: two locals across the clobbers take ESI/EDI, this=EBX
    int y = g_ssSink[5] + 2;
    g_ssClob();
    g_ssSink[3] = x + (int)this;
    g_ssClob();
    g_ssSink[4] = (int)text + (int)text2 + x + y + (int)this;
    return true;
}

char g_screenObj[0x180];

extern "C" __declspec(dllexport) bool HarnessEntry()
{
    // 0x26050+0x71C (C_vt_003A9170::V02): push 0x55A120 (g_screenMgr.m_s0D90) -> call
    return Func_72A30(&g_screenMgr.m_s0D90);
}
