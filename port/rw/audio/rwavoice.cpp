// PC port: RenderWare Audio's voice handles (the game's 16 one-shot "channels", CPlayerChannel in
// src/cg1/audio/audioengine.cpp: front-end clicks and jingles go through them via CSfxPlayer::Play) on the port
// mixer. Plain C++ for the port build only.
//
// A handle keeps its parameters and a dirty mask at +0x28 the way the original does (setters only store and flag;
// RenderWare's update pushes them to the hardware voice): 0x80 frequency (+0x50, Hz), 0x100 gain (+0x54, linear),
// 0x200 pan (+0x58), 0x400 play state changed, 0x800 playing (what RwSoundHandleBusy reports), 0x2000 looped;
// +0xA4 the wave. The port applies them once a frame (RwaVoicesUpdate, from AudioEndFrame) and clears 0x800 when
// the mixer has played the wave. 3D: port/rw/audio/rwa3d.cpp; levels and bins: Apply below (pc-port.md "Audio:
// the Xbox mix"); FX-in voices (CEngineDsp's two filter voices) play a GP output bin on the front speakers
// (ApplyFxIn: the player car's engine).
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rwaudio.h"

namespace {

// An output path (RwaMixDescCreate: a set of mix bins, RwaMixDescAddEntry adds one) and its path voice (RwaMixLevelsCreate) with one level
// per bin (RwVoiceSetChannelLevel). A voice handle routed to a path voice (RwaVoiceSetMixLevels) plays at the loudest of its
// speaker levels scaled by its pan (front left / right: the game's stereo configuration folds the rest onto them),
// and on its effect-send bins (DS 6..30) at their own levels: the engine layers' DSP-filter sends.
struct RwaPath {
    int count;
    int bins[16];
};
struct RwaPathVoice {
    unsigned magic;
    int count;
    float level[16];
    const RwaPath *path;
};
const unsigned kPathVoiceMagic = 0x50415448;   // 'PATH'

// RenderWare's output bin -> DirectSound mix bin (the byte table at 0x3C3D88): 1 FL, 2 FR, 3 BL, 4 BR, 5 centre,
// 6 LFE, 7 the I3DL2 send, 8.. the effect sends (DS 11..30).
int DsBin(int rwBin)
{
    static const unsigned char kTable[] = {0, 0, 1, 4, 5, 2, 3, 10, 11, 12, 13, 14, 15, 16, 17, 18,
                                           19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30};
    return rwBin >= 0 && rwBin < (int)sizeof kTable ? kTable[rwBin] : -1;
}

// creation flags (the descriptor's first word, kept at +0x28 by 0x20CA50)
enum : unsigned {
    C_2D = 0x1000000,          // a 2D voice (no DS3D): stereo pan on the front bins
    C_HEADROOM = 0x400000,     // own headroom: -mB(descriptor +0x10)
    C_STREAMING = 0x68000,     // 0x20CA50's streaming / FX-in kinds; 0x20000 without 0x8000 = DSBCAPS_FXIN
};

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
    unsigned create;           // creation flags (C_*)
    float headroom;            // the voice headroom as a linear gain
    paudio::Voice *fxin;       // an FX-in voice: the GP output bin it plays (CEngineDsp's filter voices)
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

// The voice's level and bins as 0x20D0F0 (RenderWare's per-frame voice update) gives them to DirectSound:
//   volume  = gain x the 3D distance gain (DS3D) x the voice headroom (2D 602 mB, 3D 0 mB, or the voice's own),
//             and for a 3D voice the HRTF's 6 dB;
//   bins    = 2D: front left / right from the pan, linear as 0x20D0F0 computes it (L = 1 - pan for pan > 0,
//             R = 1 + pan for pan < 0: both at 0 dB in the centre; the rear bins fold onto the front in a stereo
//             configuration); 3D: the port's stereo pan of the position; both scaled by the loudest speaker level
//             of the voice's output path; plus the path's effect-send bins at their own levels (the engine
//             layers' DSP-filter send). The mixer adds each bin's 6 dB headroom.
// An FX-in voice (CEngineDsp's two engine-filter voices: the player car's engine and the other sounds of its
// vehicle sound bank, whose channels CVehicleSoundBank::LoadSet 0x149510 mutes on the speakers and sends only into the
// filters) as the original plays it. RW's per-frame update (0x20D130) only applies a path's levels / mix bins to a
// voice with a wave (+0xA4), so the FX-in voice keeps the bins it was created with (0x20CA50: the 2D list at
// 0x3C36A8 = FL, FR, C, LFE, BL, BR (+ FX send 0 with I3DL2 on), 0 mB each) and its path (RW bin 0x15 = the LFE
// send) is never used. Its creation flags' low bits (7) make it positional (+0x28 bit 0x20): RW computes the
// distance gain itself (0x1F7BC0 bit 0: 1 inside min, (max - d) / ((d - min) rolloff + max - min) up to max, 0
// beyond; CEngineDsp sets 10 / 50 and Update places it at the car every frame) and the speaker volumes
// (0x20B8F0; stereo: a constant-power FL / FR pan from the angle, C / LFE / rear 0; mono: FL = FR = 1). Volume =
// gain (the car's m_mix) x the distance gain x the 602 mB own headroom.
void ApplyFxIn(RwaVoiceHandle *h, paudio::Voice *out)
{
    Rwa3D s3;
    float dist = 1.0f;
    bool positioned = Rwa3DCompute(h->pos, NULL, h->minDistance, h->maxDistance, &s3);
    float l = 1.0f, r = 1.0f;
    if (positioned) {
        float mn = h->minDistance, mx = h->maxDistance, d = s3.distance;
        float rolloff = RwaListenerRolloff();
        if (d > mx)
            dist = 0.0f;
        else if (d >= mn) {
            float span = mx - mn, x = (d - mn) * rolloff;
            if (x < 1e-5f && span < 1e-5f)
                span = 1e-5f;
            dist = (span - (d - mn)) / (x + span);
        }
        if (RwaSpeakerConfig() != 2) {   // stereo: constant power, 0.707 each in the centre
            l = s3.left * 0.70710678f;
            r = s3.right * 0.70710678f;
        }
    } else if (RwaSpeakerConfig() != 2) {
        l = r = 0.70710678f;
    }
    static int s_on = -1;   // $B3_AUDIO_FXIN=0 mutes them (A/B measurements of the player's engine)
    if (s_on < 0) {
        const char *e = getenv("B3_AUDIO_FXIN");
        s_on = !(e && *e == '0');
    }
    paudio::BinGain bins[2] = {{paudio::BIN_FL, l}, {paudio::BIN_FR, r}};
    paudio::VoiceSetMixBins(out, bins, 2);
    paudio::VoiceSetVolume(out, s_on ? h->gain * dist * h->headroom : 0.0f);
}

void Apply(RwaVoiceHandle *h, paudio::Voice *out)
{
    if (out == h->fxin) {
        ApplyFxIn(h, out);
        return;
    }
    Rwa3D s3;
    bool is3d = !(h->create & C_2D) && Rwa3DCompute(h->pos, h->vel, h->minDistance, h->maxDistance, &s3);
    if (!is3d)
        s3.gain = s3.left = s3.right = s3.pitch = 1.0f;
    unsigned rate = RwaWaveRate(h->wave);
    if (rate && h->frequency > 0)
        paudio::VoiceSetPitch(out, h->frequency * s3.pitch / rate);
    float level = 1.0f;
    paudio::BinGain bins[paudio::BIN_MAX_PER_VOICE];
    int n = 2;
    if (h->path) {
        level = 0.0f;
        const RwaPath *p = h->path->path;
        for (int i = 0; i < h->path->count; i++) {
            int b = p ? DsBin(p->bins[i]) : 0;
            if (b >= 0 && b < 6)
                level = h->path->level[i] > level ? h->path->level[i] : level;
        }
        n += RwaPathVoiceBins((int)(size_t)h->path, bins + 2, paudio::BIN_MAX_PER_VOICE - 2, false);
    }
    float l, r;
    if (is3d) {
        l = s3.left;
        r = s3.right;
    } else {
        float p = h->pan < -1 ? -1 : h->pan > 1 ? 1 : h->pan;
        l = p > 0 ? 1 - p : 1;
        r = p < 0 ? 1 + p : 1;
    }
    bins[0].bin = paudio::BIN_FL;
    bins[0].gain = l * level;
    bins[1].bin = paudio::BIN_FR;
    bins[1].gain = r * level;
    paudio::VoiceSetMixBins(out, bins, n);
    paudio::VoiceSetVolume(out, h->gain * s3.gain * h->headroom * (is3d ? kHrtfGain : 1.0f));
    if (!(h->flags & F_LOOPED))
        paudio::VoiceStopLoop(out);
}

} // namespace

void RwaVoicesUpdate()
{
    static unsigned s_frame;
    if (Rwa3DLog() && ++s_frame % 60 == 0) {   // $B3_AUDIO3DLOG: once a second, every playing channel's 3D values
        for (RwaVoiceHandle *h = s_handles; h; h = h->next) {
            if (h->fxin) {
                Rwa3D s3;
                bool placed = Rwa3DCompute(h->pos, NULL, h->minDistance, h->maxDistance, &s3);
                fprintf(stderr, "audio3d:   fx-in %p gain %.3f %s d %.1f [%.0f..%.0f] L %.2f R %.2f\n", (void *)h,
                        h->gain, placed ? "placed" : "unplaced", s3.distance, h->minDistance, h->maxDistance,
                        s3.left, s3.right);
            }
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
        if (h->fxin)
            Apply(h, h->fxin);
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
        Apply(h, h->out);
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

// RW 0x0020B450 RwaVoiceCreate
// RwaVoiceCreate (0x20CA50 through 0x1F6050): a voice handle from the descriptor `desc` = {creation flags, +0x04,
// +0x08 the GP mix bin an FX-in voice reads, +0x0C the mix-bin list, +0x10 the headroom as a linear level}. The
// flags (the game ORs its own into RenderWare's defaults): 0x1000000 a 2D voice, 0x400000 its own headroom
// (-mB(+0x10): the channels' 0.5 = 602 mB), 0x20000 (without 0x8000) a DSBCAPS_FXIN voice. Otherwise the device's
// headroom: 602 mB for 2D voices, 0 for 3D ones (0x20BEB0).
int RwaVoiceCreate(int, void *descp, int, int, int)
{
    RwaVoiceHandle *h = (RwaVoiceHandle *)calloc(1, sizeof *h);
    h->frequency = 22050.0f;
    h->gain = 1.0f;
    h->pos[0] = h->pos[1] = h->pos[2] = FLT_MIN;
    h->minDistance = 10.0f;
    h->maxDistance = 50.0f;
    const unsigned *desc = (const unsigned *)descp;
    h->create = desc ? desc[0] : C_2D;
    float own = 0;
    if (desc && (h->create & C_HEADROOM))
        memcpy(&own, &desc[4], 4);
    h->headroom = own > 0 ? paudio::MillibelsToGain(paudio::GainToMillibels(own))
                          : (h->create & C_2D) ? RwaHeadroomGain2D() : RwaHeadroomGain3D();
    if (desc && (h->create & C_STREAMING) == 0x20000) {
        h->fxin = paudio::VoiceCreateFxIn((int)desc[2]);
        paudio::VoiceSetVolume(h->fxin, 0.0f);
        if (Trace())
            fprintf(stderr, "audio: FX-in voice %p reads GP bin 0x%X (flags 0x%X)\n", (void *)h, desc[2], h->create);
    }
    if (Trace() && desc)
        fprintf(stderr, "audio: voice handle %p flags 0x%X desc[1] 0x%X desc[2] 0x%X desc[3] 0x%X\n", (void *)h,
                desc[0], desc[1], desc[2], desc[3]);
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

// RW 0x0020BC40 RwaVoiceSetMinDistance
// RwaVoiceSetMinDistance (the game's default 10).
void RwaVoiceSetMinDistance(int handle, float d)
{
    RwaVoiceHandle *h = (RwaVoiceHandle *)(size_t)handle;
    if (h)
        h->minDistance = d;
}

// RW 0x0020BC60 RwaVoiceSetMaxDistance
// RwaVoiceSetMaxDistance (the game's default 50).
void RwaVoiceSetMaxDistance(int handle, float d)
{
    RwaVoiceHandle *h = (RwaVoiceHandle *)(size_t)handle;
    if (h)
        h->maxDistance = d;
}

// RW 0x001F6370 RwaMixDescCreate
// RwaPathCreate: an output path (the game asks for 5-7 bins).
int RwaMixDescCreate(int, int)
{
    return (int)(size_t)calloc(1, sizeof(RwaPath));
}

// RW 0x001F63B0 RwaMixDescAddEntry
// RwaPathAddBin: adds mix bin `bin`; returns its index (the channel id RwVoiceSetChannelLevel takes).
int RwaMixDescAddEntry(int path, int, int bin)
{
    RwaPath *p = (RwaPath *)(size_t)path;
    if (!p || p->count >= 16)
        return 0;
    p->bins[p->count] = bin;
    return p->count++;
}

// RW 0x001F5AA0 RwaMixLevelsCreate
// RwaPathVoiceCreate: the levels object of a path (every level 0 until set).
int RwaMixLevelsCreate(int path)
{
    RwaPath *p = (RwaPath *)(size_t)path;
    RwaPathVoice *v = (RwaPathVoice *)calloc(1, sizeof *v);
    v->magic = kPathVoiceMagic;
    v->count = p ? p->count : 0;
    v->path = p;
    if (Trace() && p) {
        fprintf(stderr, "audio: path voice %p bins (RW -> DS):", (void *)v);
        for (int i = 0; i < p->count; i++)
            fprintf(stderr, " %d->%d", p->bins[i], DsBin(p->bins[i]));
        fprintf(stderr, "\n");
    }
    return (int)(size_t)v;
}

// RW 0x001F5A10 RwVoiceSetChannelLevel
void RwVoiceSetChannelLevel(void *voice, int channel, float level)
{
    RwaPathVoice *v = (RwaPathVoice *)voice;
    if (v && v->magic == kPathVoiceMagic && channel >= 0 && channel < 16) {
        if (Trace() && v->path && channel < v->path->count && DsBin(v->path->bins[channel]) >= 6 &&
            fabsf(level - v->level[channel]) > 0.05f) {
            static int n;
            if (n++ < 400)
                fprintf(stderr, "audio: path voice %p send DS bin %d level %.3f\n", (void *)v,
                        DsBin(v->path->bins[channel]), level);
        }
        v->level[channel] = level;
    }
}

// RW 0x0020C2D0 RwaVoiceSetMixLevels
// RwaVoiceSetPathVoice: routes a voice handle or a stream's output voice (port/rw/audio/rwastream.cpp) to a path
// voice (0 = unrouted).
void RwaVoiceSetMixLevels(void *handle, int pathVoice)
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

int RwaPathVoiceBins(int pathVoice, paudio::BinGain *out, int max, bool speakers)
{
    RwaPathVoice *v = (RwaPathVoice *)(size_t)pathVoice;
    if (!v || v->magic != kPathVoiceMagic || !v->path)
        return 0;
    int n = 0;
    for (int i = 0; i < v->count && i < 16 && n < max; i++) {
        int b = DsBin(v->path->bins[i]);
        if (b < 0 || (!speakers && b < 6) || v->level[i] <= 0)
            continue;
        out[n].bin = b;
        out[n].gain = v->level[i];
        n++;
    }
    return n;
}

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
