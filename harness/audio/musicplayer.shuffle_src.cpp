// What src/audio/shuffle.cpp has for the music player. Written out: that file also has CMusicStream::Init, which stands in here.
#include "audio/musicplayerdata.h"

const int knMusicBlockSamples = 2048;
extern const float krStreamBlockTime = (float)knMusicBlockSamples / 44.1f;

// 0x1556C0
void ShuffleBytes(unsigned count, unsigned char *bytes)
{
    for (unsigned i = 0; i < count; i++) {
        unsigned j = g_soundRandom.Int() % (count - i) + i;
        unsigned char t = bytes[i];
        unsigned char u = bytes[j];
        bytes[j] = t;
        bytes[i] = u;
    }
}
