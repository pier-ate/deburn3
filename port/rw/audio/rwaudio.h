// PC port: shared helpers of the RenderWare Audio port (port/rw/audio/).
#pragma once

#include <port/audio.h>

// A wave (wave dictionary entry, port/rw/audio/rwawave.cpp) as a mixer voice: decoded (PCM 8/16-bit or Xbox
// ADPCM), queued from `startFrame`, looping over the whole wave when `loop`. 0 if the wave has no data.
paudio::Voice *RwaWavePlay(const unsigned char *wave, unsigned startFrame, bool loop, unsigned *frames = 0);
// The wave's playback rate (its target format), 0 if unknown.
unsigned RwaWaveRate(const unsigned char *wave);
// Called once a frame by AudioEndFrame: applies the channel voices' parameters, retires finished voices.
void RwaVoicesUpdate();
