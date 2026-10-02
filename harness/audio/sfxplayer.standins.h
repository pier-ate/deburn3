// Shared stand-ins for the CSfxPlayer cue TUs (audio_008/010/012/013).
#include "common/conv.h"
#include "common/pin.h"
#include "audio/sfxplayer.h"

CSfxPlayer g_sfx;
void *volatile harness_escape_sfx = &g_sfx;
static void (*volatile g_sfxClobber)();

// 0x141010: channel=EAX, `this` unused, six stack dwords, ret 0x18.
volatile int g_sfxChannel;
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id);
    CONV_STACK(volume);
    CONV_STACK(pitch);
    CONV_STACK(loop);
    CONV_STACK(fade);
    g_sfxChannel = channel;
    g_sfxClobber();
    g_sfxChannel = (int)id + (int)volume + (int)pitch + loop + (int)fade;
}

// RenderWare audio: cdecl library code outside LTCG.
extern "C" void RwSoundStop(RwSound *sound, int flags) { g_sfxChannel = flags; g_sfxClobber(); }
extern "C" void RwSoundSetCallback(RwSound *sound, void *cb) { g_sfxChannel = (int)cb + 1; g_sfxClobber(); g_sfxChannel = 2; }
PIN_FUNC(RwSoundStop);
PIN_FUNC(RwSoundSetCallback);
