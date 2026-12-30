// Harness driver for src/frontend/flow/options.cpp.
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/savegame.h"
#include "game/b3game.h"
#include "input/options.h"
#include "common/conv.h"
#include "w4a_align.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

CB3Game g_game;
CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
void *volatile g_escape[] = { &g_game, &g_options, &g_frontEndShared.m_inGameMenu, &g_screenMgr, &g_menuFlow };

static void (*volatile g_clob)();
static volatile int g_sink[8];

// 0x20860: this=EDI.
void CGameOptions::ApplySound()
{
    int x = g_sink[0];
    g_sink[5] = sfxVolume + x;
    g_clob();
    g_sink[6] = musicVolume + x;
    g_clob();
    g_sink[7] = djOn + x;
    g_sink[1] = x * 3;
    g_sink[2] = x * 5;
}
// 0x20800: this=EAX.
void CGameOptions::Apply()
{
    g_sink[3] = rumble[0] + (int)this;
    g_sink[4] = screenX;
    g_clob();
}
// 0x82FC0: this=EAX, flag on the stack (ret 4).
bool CB3MyBurnoutSettingsControllerPage::Prepare(bool x)
{
    CONV_STACK(x);
    g_sink[0] = (int)this;
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[1] = x;
    return true;                        // esc531: the game's 0x82FC0 returns true (mov al,1 at 0x83258)
}
// 0x828F0: this=EBX, flag on the stack (ret 4).
bool CB3MyBurnoutSettingsAudioPage::Prepare(bool x)
{
    CONV_STACK(x);
    int *p = (int *)this;
    g_sink[2] = p[1];
    W4A_NEEDS_ALIGNED();
    g_clob();
    for (int i = 0, n = g_sink[1]; i < n; i++) {      // ESI/EDI are taken by the loop
        g_clob();
        g_sink[3] = p[i] + n + x;
    }
    p[3] = 0;
    return true;
}
// 0x84E20: this=EAX.
bool CB3MyBurnoutSettingsGameplayPage::Prepare()
{
    g_sink[4] = (int)this;
    g_clob();
    return true;
}

CB3MyBurnoutSettingsDetailState g_state400;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state400;
    s->OnMessage(msg, 0, b, c);
}
#include "training.state.cpp"
