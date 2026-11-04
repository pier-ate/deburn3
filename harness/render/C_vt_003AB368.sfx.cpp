// Stand-in for CSfxPlayer::Play (0x141010: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18) and the
// sound player global, used by CB3HUDBoostBar::MessagesUpdate (0x4D310).
#include "audio/sfxplayer.h"
#include "core/conv.h"

static void (*volatile g_sfxClob)();
static void *volatile g_sfxSink;
CSfxPlayer g_sfx;
void *volatile g_sfxEscape[] = { &g_sfx };
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_sfxSink = (void *)channel;
    g_sfxClob();
    g_sfxSink = (void *)((int)id + (int)volume + (int)pitch + loop + *(int *)&fade);
}
// esc418 tried: a CSfxPlayer::PlayBoostGain 0x140DF0 stand-in (this=EAX, conv SAME; it is unresolved here, an
// opaque cdecl call): TU 6053 -> 6053, 0x4C390 unchanged; not kept.
