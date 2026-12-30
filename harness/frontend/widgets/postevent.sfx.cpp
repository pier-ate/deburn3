// Stand-ins for the CSfxPlayer cues UpdateSummary plays (g_sfx); the game's bodies are not in this unit.
// esc346: every game cue calls 0x141010 (audio, full caller-saved set: tools/xmmclobber.py game_set ALL), so each
// stand-in calls an opaque pointer; plain stores let UpdateSummary keep XMM1/XMM7 live across PlaySwoosh.
#include "audio/sfxplayer.h"
int g_w500SfxSink[4];
static void (*volatile g_w500SfxClob)();
void CSfxPlayer::PlayPointsTotal() { g_w500SfxSink[0] = (int)this; g_w500SfxClob(); }
void CSfxPlayer::PlayPointsMulti() { g_w500SfxSink[1] = (int)this; g_w500SfxClob(); }
void CSfxPlayer::PlayCash() { g_w500SfxSink[2] = (int)this; g_w500SfxClob(); }
void CSfxPlayer::PlayTakedownRow(int step) { g_w500SfxSink[3] = step + (int)this; g_w500SfxClob(); }
// esc359: this read before and after the call (game this=ESI: reads +0x13 and +0x7C around its 0x141010 call)
void CSfxPlayer::PlaySwoosh() { g_w500SfxSink[0] += ((char *)this)[0x13]; g_w500SfxClob(); g_w500SfxSink[1] = *(int *)((char *)this + 0x7C); }
