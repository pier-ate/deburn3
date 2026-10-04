// Harness driver for src/online/C_vt_003ABE64.cpp.
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "net/netsession_min.h"
#include "online/statkeys.h"
#include "common/pin.h"
#define FE_DEFINE_SCREEN_GLOBALS
#include "../frontend/fe_standins.h"
CTextBank *g_textBank;
COnlinePlayerInput g_onlinePlayers[8];
#define ONL_WIDGETMGR
#define ONL_POLL
#define ONL_LOBBY
#include "../frontend/online/online_standins.h"
// 0x141010 CSfxPlayer::Play: channel=EAX, `this` unused, six stack dwords, ret 0x18.
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id);
    CONV_STACK(volume);
    CONV_STACK(pitch);
    CONV_STACK(loop);
    CONV_STACK(fade);
    g_onlSink[7] = channel;
    g_onlClob();
    g_onlSink[8] = (int)id + (int)volume + (int)pitch + loop + (int)fade;
}

// 0xB4A90: code on the stack, ret 4; calls out.
void __stdcall ShowLobbyError(int code)
{
    CONV_STACK(code);
    g_onlClob();
    g_onlSink[5] = code;
}
PIN_FUNC(ShowLobbyError);
// 0xB4B10: this=EAX; tail-jumped to.
void C_vt_003ABE64::Func_B4B10()
{
    g_onlSink[6] = (int)this;
    g_onlClob();
}
void C_vt_003ABE64::Slot1() {}
C_vt_003ABE64 g_screen;
void *volatile g_b64Esc[] = { &g_netSession, &g_screen };

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Slot0();
}
