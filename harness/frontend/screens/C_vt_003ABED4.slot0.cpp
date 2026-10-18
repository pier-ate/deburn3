// Stand-ins for Slot0 (0x84260): the menu input queries as the real bodies (MenuAccept this=ESI, the
// others this=EDX, player=AL), CSfxPlayer::Func_141440 / Play and the prompt widget's Func_D5DA0.
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "audio/sfxplayer.h"
#include "common/conv.h"
#include "../../../src/game/game_001.cpp"
#include "../../../src/game/game_002.cpp"
#include "../../../src/app/app_006.cpp"

float volatile g_timeNow;
static void (*volatile g_s0Fp)();
static volatile int g_s0Sink[8];

// 0x141440: this=EAX, calls out.
void CSfxPlayer::Func_141440() { g_s0Sink[0] = m_enabled; g_s0Fp(); }

// 0x141010 CSfxPlayer::Play: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18.
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_s0Sink[1] = channel;
    g_s0Fp();
    g_s0Sink[2] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}

// 0xD5DA0 (this=ESI, three stack args, ret 0xC).
void CB3PromptsComponent::Func_D5DA0(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK(ab);
    CONV_STACK(c);
    g_s0Sink[3] = a + b + c;
    g_s0Fp();
    g_s0Sink[4] = ((volatile int *)this)[1];
    g_s0Sink[5] = ((volatile int *)this)[2];
}
