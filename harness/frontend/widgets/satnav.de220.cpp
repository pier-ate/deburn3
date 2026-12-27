// Stand-in for 0xDE220 UpdateIntro (p542_fe): CSfxPlayer::PlayResolve 0x141550 (this=EAX, caller-pop).
#include "audio/sfxplayer.h"

static void (*volatile g_de220Clob)();
static volatile int g_de220Sink;

__declspec(noinline) void CSfxPlayer::PlayResolve()
{
    g_de220Sink = (int)this;
    g_de220Clob();
}
