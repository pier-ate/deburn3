// Stand-ins for 0xB9180 (C_vt_003AB478::Layout, p414_fron): the sfx player, its cue helpers and the globals.
#include "frontend/C_vt_003AB478.h"
#include "frontend/fecommon.h"
#include "audio/sfxplayer.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_lyClob)();
static volatile int g_lySink[8];

CSfxPlayer g_sfx;
extern float g_fe_56FCA0;
char g_feCameraTarget[16];
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56FCA0
void *volatile g_lyEsc[] = { &g_sfx, g_feCameraTarget };

// 0x141010 CSfxPlayer::Play: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18.
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_lySink[0] = channel;
    g_lyClob();
    g_lySink[1] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
// 0x1423F0 / 0x142420: this=EAX, each plays a cue; they call out.
void CSfxPlayer::Func_1423F0() { g_lySink[2] = (int)this; g_lyClob(); }
void CSfxPlayer::Func_142420() { g_lySink[3] = (int)this; g_lyClob(); g_lySink[4] = 1; }
