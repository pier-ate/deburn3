// Harness driver for src/frontend/online/C_vt_003ABF9C.cpp.
#include "frontend/online/screens_C_vt_003ABF9C.h"
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
#define ONL_WIDGETMGR
#define ONL_PROMPTTEXTS
#define ONL_LOBBY
#define ONL_CCC90
#define ONL_POLL
#define ONL_ALIGNED_CALLEE
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

void COnlineScreen3ABF9C::Slot1() {}
COnlineScreen3ABF9C g_screen;
// 0x141010 CSfxPlayer::Play: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18.
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_onlSink[20] = channel;
    g_onlClob();
    g_onlSink[21] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_screen.ShowResultPrompt(0);
    g_screen.ShowResultPrompt(1);
    CScreen *vs = &g_screen;
    vs->Slot0();
    g_screen.PollBack();
    g_screen.Func_B0D20();
    static UTF16 s_rankText[64];
    FormatRankField(g_screen.m_phase, s_rankText, g_screen.m_pad04[0]);
}
