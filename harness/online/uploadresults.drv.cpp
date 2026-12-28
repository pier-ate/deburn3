// Harness driver for src/online/uploadresults.cpp.
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/online/lobbypage.h"
#include "net/netsession_min.h"
#include "online/lobbyerrorbox.h"
#include "common/pin.h"
#define FE_DEFINE_SCREEN_GLOBALS
#include "../frontend/fe_standins.h"
#define ONL_WIDGETMGR
#define ONL_POLL
#define ONL_LOBBY
#include "../frontend/online/online_standins.h"
// 0x141010 CSfxPlayer::Play: channel=EAX, `this` unused, six stack dwords, ret 0x18.
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id);
    CONV_STACK(volume);
    CONV_STACK(pitch);
    CONV_STACK(loop);
    CONV_STACK(fade);
    g_onlSink[7] = (int)bank;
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
void CB3OnlineUploadResultsPage::SubmitRanking()
{
    g_onlSink[6] = (int)this;
    g_onlClob();
}
void CB3OnlineUploadResultsPage::Release() {}
CB3OnlineUploadResultsPage g_screen;
void *volatile g_b64Esc[] = { &g_netSession, &g_screen };

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen;
    s->Update();
}
