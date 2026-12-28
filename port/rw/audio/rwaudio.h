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
// The loudest level of a path voice (RwaMixLevelsCreate), -1 if `pathVoice` is not one.
float RwaPathVoiceLevel(int pathVoice);
// A path voice's levels as DirectSound mix bins (RenderWare's bin -> DSMIXBIN table at 0x3C3D88): speaker bins
// (DS 0..5) are skipped when `speakers` is false; returns the count written (at most `max`).
int RwaPathVoiceBins(int pathVoice, paudio::BinGain *out, int max, bool speakers);

// The device (port/rw/audio/rwadevice.cpp): the voice headrooms as linear gains (2D 602 mB, 3D 0 mB from the
// game's descriptor) and the speaker configuration (1 stereo, 2 mono, 4 surround).
float RwaHeadroomGain2D();
float RwaHeadroomGain3D();
int RwaSpeakerConfig();
// The Xbox HRTF's level (the XDK: "the HRTF processing applies the equivalent of 6-dB attenuation", so 3D voices
// with 0 mB headroom balance 2D voices with 600 mB); the port pans 3D voices without HRTF filtering.
const float kHrtfGain = 0.5f;

// Streams (port/rw/audio/rwastream.cpp): a stream's output voice (RwStreamGetVoice) and its routing to a path
// voice (RwaVoiceSetMixLevels); RwaStreamsUpdate (AudioEndFrame) re-applies the path levels.
bool RwaIsStreamVoice(const void *p);

// 3D (port/rw/audio/rwa3d.cpp): a source's distance gain, stereo gains (constant power, 1 = centre) and doppler
// pitch factor against the nearest placed listener. False (and neutral values) for a 2D source: position unset
// (FLT_MIN), no listener placed, or $B3_AUDIO3D=0.
struct Rwa3D {
    float gain, left, right, pitch, distance;
};
bool Rwa3DCompute(const float *pos, const float *vel, float minDistance, float maxDistance, Rwa3D *out);
void Rwa3DListenerPos(float *pos);
float RwaListenerRolloff();   // the listener object's rolloff factor (the game's 0.01; 1 until set)
bool Rwa3DLog();   // $B3_AUDIO3DLOG set
void RwaStreamVoiceRoute(void *voice, int pathVoice);
void RwaStreamsUpdate();
