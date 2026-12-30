// What ShuffleBytes (0x1556C0, src/audio/shuffle.cpp) needs: its random numbers and a caller like CMusicPlayer::ShuffleDjOrder.
#include "audio/musicplayerdata.h"

CRandom g_soundRandom;
void *volatile harness_escape_shuffle[] = { &g_soundRandom };
unsigned char g_shuffleOrder[64];

extern "C" __declspec(dllexport) void HarnessShuffle(unsigned count)
{
    ShuffleBytes(count, g_shuffleOrder);
}
