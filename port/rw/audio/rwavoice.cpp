// PC port: RenderWare Audio's voice handles (the game's 16 one-shot "channels", CPlayerChannel in
// src/cg1/audio/audioengine.cpp: front-end clicks and jingles go through them via CSfxPlayer::Play) on the port
// mixer. Plain C++ for the port build only.
//
// A handle keeps its parameters and a dirty mask at +0x28 the way the original does (setters only store and flag;
// RenderWare's update pushes them to the hardware voice): 0x80 frequency (+0x50, Hz), 0x100 gain (+0x54, linear),
// 0x200 pan (+0x58), 0x400 play state changed, 0x800 playing (what RwSoundHandleBusy reports), 0x2000 looped;
// +0xA4 the wave. The port applies them once a frame (RwaVoicesUpdate, from AudioEndFrame) and clears 0x800 when
// the mixer has played the wave. Not done yet: 3D position / velocity / distances (Rw20BC40 / Rw20BC60 /
// RwDspSetPosition / RwSoundSetVelocity are still stubs), the output-path channel levels.
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rwaudio.h"

namespace {

// An output path (Rw1F6370: a set of mix bins, Rw1F63B0 adds one) and its path voice (Rw1F5AA0) with one level
// per bin (RwVoiceSetChannelLevel). A voice handle routed to a path voice (Rw20C2D0) plays at the loudest of its
// levels: the port's output is stereo, so only "silent on every bin" (PlayLooped's second handle) and "audible"
// matter; the front / rear / centre split is not modelled.
struct RwaPath {
    int count;
    int bins[16];
};
struct RwaPathVoice {
    unsigned magic;
    int count;
    float level[16];
};
const unsigned kPathVoiceMagic = 0x50415448;   // 'PATH'

struct RwaVoiceHandle {
    unsigned char pad00[0x28];
    unsigned flags;            // +0x28
    unsigned char pad2c[0x24];
    float frequency;           // +0x50
    float gain;                // +0x54
    float pan;                 // +0x58
    unsigned char pad5c[0x48];
    unsigned char *wave;       // +0xA4
    // ---- port
    unsigned start;            // start offset (frames) for the next play
    RwaPathVoice *path;        // output levels (0 = full)
    float pos[3], vel[3];      // 3D (RwDspSetPosition / RwSoundSetVelocity; pos FLT_MIN = 2D)
    float minDistance, maxDistance;
    paudio::Voice *out;
    RwaVoiceHandle *next;      // every handle (they live as long as the game)
};
static_assert(offsetof(RwaVoiceHandle, flags) == 0x28 && offsetof(RwaVoiceHandle, frequency) == 0x50 &&
              offsetof(RwaVoiceHandle, wave) == 0xA4, "RwaVoiceHandle layout");

enum : unsigned {
    F_FREQ = 0x80, F_GAIN = 0x100, F_PAN = 0x200, F_STATE = 0x400, F_PLAYING = 0x800, F_LOOPED = 0x2000,
};

RwaVoiceHandle *s_handles;

bool Trace()
{
    static int on = -1;
    if (on < 0)
        on = getenv("B3_AUDIOLOG") != NULL;
    return on != 0;
}

void Stop(RwaVoiceHandle *h)
{
    if (h->out) {
        paudio::VoiceDestroy(h->out);
        h->out = NULL;
    }
}

void Apply(RwaVoiceHandle *h)
{
    Rwa3D s3;
    bool is3d = Rwa3DCompute(h->pos, h->vel, h->minDistance, h->maxDistance, &s3);
    unsigned rate = RwaWaveRate(h->wave);
    if (rate && h->frequency > 0)
        paudio::VoiceSetPitch(h->out, h->frequency * s3.pitch / rate);
    float level = 1.0f;
    if (h->path) {
        level = 0.0f;
        for (int i = 0; i < h->path->count; i++)
            level = h->path->level[i] > level ? h->path->level[i] : level;
    }
    paudio::VoiceSetVolume(h->out, h->gain * level * s3.gain);
    if (is3d) {
        paudio::VoiceSetGains(h->out, s3.left, s3.right);
    } else {
        float p = h->pan < -1 ? -1 : h->pan > 1 ? 1 : h->pan;   // constant-power pan, 0 = centre
        float a = (p + 1) * 0.785398f;
        paudio::VoiceSetGains(h->out, cosf(a) * 1.41421f, sinf(a) * 1.41421f);
    }
    if (!(h->flags & F_LOOPED))
        paudio::VoiceStopLoop(h->out);
}

} // namespace

void RwaVoicesUpdate()
{
    static unsigned s_frame;
    if (Rwa3DLog() && ++s_frame % 60 == 0) {   // $B3_AUDIO3DLOG: once a second, every playing channel's 3D values
        for (RwaVoiceHandle *h = s_handles; h; h = h->next) {
            if (!h->out)
                continue;
            Rwa3D s3;
            bool is3d = Rwa3DCompute(h->pos, h->vel, h->minDistance, h->maxDistance, &s3);
            fprintf(stderr, "audio3d:   channel '%s' gain %.2f %s pos (%.1f %.1f %.1f) d %.1f [%.0f..%.0f] "
                    "gain3d %.3f L %.2f R %.2f pitch %.3f pan %.2f\n",
                    h->wave ? (const char *)(size_t)*(unsigned *)(h->wave + 4) : "?", h->gain, is3d ? "3d" : "2d",
                    h->pos[0], h->pos[1], h->pos[2], s3.distance, h->minDistance, h->maxDistance, s3.gain, s3.left,
                    s3.right, s3.pitch, h->pan);
        }
    }
    for (RwaVoiceHandle *h = s_handles; h; h = h->next) {
        if (h->flags & F_STATE) {
            h->flags &= ~F_STATE;
            Stop(h);
            if (h->flags & F_PLAYING) {
                h->out = RwaWavePlay(h->wave, h->start, (h->flags & F_LOOPED) != 0);
                h->start = 0;
                if (!h->out)
                    h->flags &= ~F_PLAYING;
                else if (Trace())
                    fprintf(stderr, "audio: channel %p plays '%s' (freq %.0f, gain %.2f%s)\n", (void *)h,
                            (const char *)(size_t)*(unsigned *)(h->wave + 4), h->frequency, h->gain,
                            (h->flags & F_LOOPED) ? ", looped" : "");
            }
        }
        if (!h->out)
            continue;
        paudio::Done d[4];
        bool finished = false;
        while (int n = paudio::VoicePollDone(h->out, d, 4))
            finished = finished || n > 0;
        if (finished && !paudio::VoiceQueued(h->out)) {
            Stop(h);
            h->flags &= ~F_PLAYING;
            continue;
        }
        Apply(h);
    }
}

namespace {
bool IsHandle(void *p)
{
    for (RwaVoiceHandle *h = s_handles; h; h = h->next)
        if (h == p)
            return true;
    return false;
}
} // namespace

extern "C" {

// RW 0x0020B450 Rw20B450
// RwaVoiceCreate: a voice handle on the effects / output path `desc` describes (ignored by the port: stereo out).
int Rw20B450(int, void *, int, int, int)
{
    RwaVoiceHandle *h = (RwaVoiceHandle *)calloc(1, sizeof *h);
    h->frequency = 22050.0f;
    h->gain = 1.0f;
    h->pos[0] = h->pos[1] = h->pos[2] = FLT_MIN;
    h->minDistance = 10.0f;
    h->maxDistance = 50.0f;
    h->next = s_handles;
    s_handles = h;
    return (int)(size_t)h;
}

// RW 0x0020BEB0 RwSoundDetachHandle
// RwaVoiceSetWave: the wave the voice plays (0 detaches it).
void RwSoundDetachHandle(void *handle, int wave)
{
    RwaVoiceHandle *h = (RwaVoiceHandle *)handle;
    if (!h)
        return;
    if (h->wave && (unsigned char *)(size_t)wave != h->wave) {
        Stop(h);
        h->flags &= ~F_PLAYING;
    }
    h->wave = (unsigned char *)(size_t)wave;
}

// RW 0x0020BCE0 RwSoundStopHandle
// RwaVoicePlay / Stop: play = 1 starts the wave, 0 stops it (applied at the next update).
void RwSoundStopHandle(void *handle, int play)
{
    RwaVoiceHandle *h = (RwaVoiceHandle *)handle;
    if (!h)
        return;
    if (play)
        h->flags |= F_PLAYING;
    else
        h->flags &= ~F_PLAYING;
    h->flags |= F_STATE;
}

// RW 0x0020BD20 RwSoundHandleBusy
int RwSoundHandleBusy(void *handle)
{
    RwaVoiceHandle *h = (RwaVoiceHandle *)handle;
    return h ? (h->flags >> 11) & 1 : 0;
}

// RW 0x0020BDC0 RwSoundSetLooped
void RwSoundSetLooped(int handle, int looped)
{
    RwaVoiceHandle *h = (RwaVoiceHandle *)(size_t)handle;
    if (looped)
        h->flags |= F_LOOPED;
    else
        h->flags &= ~F_LOOPED;
}

// RW 0x0020BC80 RwSoundSetFrequency
void RwSoundSetFrequency(int handle, float hz)
{
    RwaVoiceHandle *h = (RwaVoiceHandle *)(size_t)handle;
    h->frequency = hz;
    h->flags |= F_FREQ;
}

// RW 0x0020BCB0 RwDspSetValue
// RwaVoiceSetGain (linear 0..1). The game declares it with an int and with a float argument.
void RwDspSetValue(int handle, int bits)
{
    RwaVoiceHandle *h = (RwaVoiceHandle *)(size_t)handle;
    memcpy(&h->gain, &bits, 4);
    h->flags |= F_GAIN;
}
void RwDspSetValueF(int handle, float gain)
{
    RwaVoiceHandle *h = (RwaVoiceHandle *)(size_t)handle;
    h->gain = gain;
    h->flags |= F_GAIN;
}

// RW 0x0020BCD0 RwSoundGetGain
float RwSoundGetGain(void *handle)
{
    RwaVoiceHandle *h = (RwaVoiceHandle *)handle;
    return h ? h->gain : 0.0f;
}

// RW 0x0020C290 RwSoundSetPan
void RwSoundSetPan(int handle, float pan)
{
    RwaVoiceHandle *h = (RwaVoiceHandle *)(size_t)handle;
    h->pan = pan;
    h->flags |= F_PAN;
}

// RW 0x0020BD30 RwSoundSetPosition
// The start offset (samples) of the next play.
void RwSoundSetPosition(void *handle, int samples)
{
    RwaVoiceHandle *h = (RwaVoiceHandle *)handle;
    if (h)
        h->start = (unsigned)samples;
}

// RW 0x0020BDB0 RwSoundGetPosition
int RwSoundGetPosition(void *handle)
{
    RwaVoiceHandle *h = (RwaVoiceHandle *)handle;
    return h && h->out ? (int)paudio::VoicePlayedFrames(h->out) : 0;
}

// RW 0x0020BC00 RwDspSetPosition
// RwaVoiceSetPosition: the 3D position (FLT_MIN components = unset: 2D).
void RwDspSetPosition(int handle, const float *pos)
{
    RwaVoiceHandle *h = (RwaVoiceHandle *)(size_t)handle;
    if (h && pos)
        memcpy(h->pos, pos, sizeof h->pos);
}

// RW 0x0020BC20 RwSoundSetVelocity
void RwSoundSetVelocity(int handle, const float *vel)
{
    RwaVoiceHandle *h = (RwaVoiceHandle *)(size_t)handle;
    if (h && vel)
        memcpy(h->vel, vel, sizeof h->vel);
}

// RW 0x0020BC40 Rw20BC40
// RwaVoiceSetMinDistance (the game's default 10).
void Rw20BC40(int handle, float d)
{
    RwaVoiceHandle *h = (RwaVoiceHandle *)(size_t)handle;
    if (h)
        h->minDistance = d;
}

// RW 0x0020BC60 Rw20BC60
// RwaVoiceSetMaxDistance (the game's default 50).
void Rw20BC60(int handle, float d)
{
    RwaVoiceHandle *h = (RwaVoiceHandle *)(size_t)handle;
    if (h)
        h->maxDistance = d;
}

// RW 0x001F6370 Rw1F6370
// RwaPathCreate: an output path (the game asks for 5-7 bins).
int Rw1F6370(int, int)
{
    return (int)(size_t)calloc(1, sizeof(RwaPath));
}

// RW 0x001F63B0 Rw1F63B0
// RwaPathAddBin: adds mix bin `bin`; returns its index (the channel id RwVoiceSetChannelLevel takes).
int Rw1F63B0(int path, int, int bin)
{
    RwaPath *p = (RwaPath *)(size_t)path;
    if (!p || p->count >= 16)
        return 0;
    p->bins[p->count] = bin;
    return p->count++;
}

// RW 0x001F5AA0 Rw1F5AA0
// RwaPathVoiceCreate: the levels object of a path (every level 0 until set).
int Rw1F5AA0(int path)
{
    RwaPath *p = (RwaPath *)(size_t)path;
    RwaPathVoice *v = (RwaPathVoice *)calloc(1, sizeof *v);
    v->magic = kPathVoiceMagic;
    v->count = p ? p->count : 0;
    return (int)(size_t)v;
}

// RW 0x001F5A10 RwVoiceSetChannelLevel
void RwVoiceSetChannelLevel(void *voice, int channel, float level)
{
    RwaPathVoice *v = (RwaPathVoice *)voice;
    if (v && v->magic == kPathVoiceMagic && channel >= 0 && channel < 16)
        v->level[channel] = level;
}

// RW 0x0020C2D0 Rw20C2D0
// RwaVoiceSetPathVoice: routes a voice handle or a stream's output voice (port/rw/audio/rwastream.cpp) to a path
// voice (0 = unrouted).
void Rw20C2D0(void *handle, int pathVoice)
{
    if (RwaIsStreamVoice(handle)) {
        RwaStreamVoiceRoute(handle, pathVoice);
        return;
    }
    if (!IsHandle(handle))
        return;
    RwaPathVoice *v = (RwaPathVoice *)(size_t)pathVoice;
    ((RwaVoiceHandle *)handle)->path = v && v->magic == kPathVoiceMagic ? v : NULL;
}

} // extern "C"

float RwaPathVoiceLevel(int pathVoice)
{
    RwaPathVoice *v = (RwaPathVoice *)(size_t)pathVoice;
    if (!v || v->magic != kPathVoiceMagic)
        return -1.0f;
    float level = 0.0f;
    for (int i = 0; i < v->count && i < 16; i++)
        level = v->level[i] > level ? v->level[i] : level;
    return level;
}
