// Stand-ins for 0xB9180 (CB3AwardTextComponent::Layout, p414_fron): the sfx player, its cue helpers and the globals.
#include "frontend/rewardtext.h"
#include "frontend/fecommon.h"
#include "audio/sfxplayer.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_lyClob)();
static volatile int g_lySink[8];


// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56FCA0
void *volatile g_lyEsc[] = { &g_sfx, &g_frontEndShared.m_white };

// 0x141010 CSfxPlayer::Play: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18.
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_lySink[0] = (int)bank;
    g_lyClob();
    g_lySink[1] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
// 0x1423F0 / 0x142420: this=EAX, each plays a cue; they call out.
void CSfxPlayer::PlayTrophy() { g_lySink[2] = (int)this; g_lyClob(); }
void CSfxPlayer::PlayDing() { g_lySink[3] = (int)this; g_lyClob(); g_lySink[4] = 1; }
