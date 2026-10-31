// Stand-ins for the CSfxPlayer cues Func_E8BC0 plays (g_sfx); the game's bodies are not in this unit.
#include "audio/sfxplayer.h"
int g_w500SfxSink[4];
void CSfxPlayer::Func_1421D0() { g_w500SfxSink[0] = (int)this; }
void CSfxPlayer::Func_1423C0() { g_w500SfxSink[1] = (int)this; }
void CSfxPlayer::PlayCash() { g_w500SfxSink[2] = (int)this; }
void CSfxPlayer::PlayCountdown(int step) { g_w500SfxSink[3] = step + (int)this; }
void CSfxPlayer::PlaySwoosh() { g_w500SfxSink[0] += (int)this; }
