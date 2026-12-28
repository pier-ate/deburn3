// PC port: RenderWare Audio sounds (the game's one-shot voices: src/cg1/audio/audioengine.cpp StartVoice / CVoice)
// on the port mixer (port/include/port/audio.h). Plain C++ for the port build only.
//
// A sound is the game-visible 0x90-byte object below. In the original it is a virtual voice: RenderWare gives it a
// hardware voice (+0x60) while it plays and the game then also sets parameters on that voice; the port never hands
// out a hardware voice (+0x60 stays 0), so the game writes the fields only, and the port applies them each frame
// (AudioEndFrame): +0x78 frequency (Hz), +0x85 volume (0..255), +0x8A bit 2 looped. +0x8A bit 1 is the "playing"
// flag the game polls (CVoice::IsPlaying); the port clears it when the mixer has played the wave.
// Not done yet: 3D (position / velocity / distances against the listener), the per-channel mix levels of the
// voice's output path (the game's front / rear / centre / LFE levels): sounds play centred at their volume.
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <windows.h>

#include "rwaudio.h"

#include <vector>

namespace {

struct RwaSound {
    unsigned char pad00[0x28];
    unsigned char stateBlock[0x08];   // +0x28 RenderWare's play-state machine (0x1FC690)
    float pos[3];                     // +0x30
    float vel[3];                     // +0x3C
    unsigned char pad48[0x18];
    void *voice;                      // +0x60 hardware voice while playing (always 0 in the port)
    unsigned char *wave;              // +0x64
    unsigned char pad68[4];
    unsigned start;                   // +0x6C start offset (samples)
    unsigned pad70;
    unsigned startTime;               // +0x74
    float frequency;                  // +0x78
    float minDistance;                // +0x7C
    float maxDistance;                // +0x80
    unsigned char b84;                // +0x84
    unsigned char volume;             // +0x85
    unsigned char b86, b87, b88, b89;
    unsigned char flags;              // +0x8A bit 1 playing, bit 2 looped, 0x18 creation flags, 0x20 fixed frequency
    unsigned char b8b;
    // ---- port
    paudio::Voice *out;
    RwaSound *next;
};
static_assert(offsetof(RwaSound, voice) == 0x60 && offsetof(RwaSound, frequency) == 0x78 &&
              offsetof(RwaSound, flags) == 0x8A, "RwaSound layout");

RwaSound *s_live;   // sounds with a mixer voice
unsigned s_time;    // RW 0x0041B880 (the audio clock the sounds' start times use)

inline unsigned U32(const unsigned char *p, unsigned off) { return *(const unsigned *)(p + off); }

bool Trace()
{
    static int on = -1;
    if (on < 0)
        on = getenv("B3_AUDIOLOG") != NULL;
    return on != 0;
}

void Unlink(RwaSound *s)
{
    for (RwaSound **p = &s_live; *p; p = &(*p)->next) {
        if (*p == s) {
            *p = s->next;
            break;
        }
    }
    s->next = NULL;
}

void StopVoice(RwaSound *s)
{
    if (s->out) {
        paudio::VoiceDestroy(s->out);
        s->out = NULL;
        Unlink(s);
    }
    s->flags &= ~0x02;
}

void Apply(RwaSound *s)
{
    Rwa3D s3;
    Rwa3DCompute(s->pos, s->vel, s->minDistance, s->maxDistance, &s3);
    unsigned rate = s->wave ? U32(s->wave, 0x2C) : 0;
    if (rate && s->frequency > 0)
        paudio::VoiceSetPitch(s->out, s->frequency * s3.pitch / rate);
    // a virtual voice plays on a DS3D hardware voice (0x20BEB0: CTRL3D | MUTE3DATMAXDISTANCE): the device's 3D
    // headroom (0 mB) and the HRTF's 6 dB; in a stereo configuration its HRTF outputs land on the front bins (the
    // pool voices' own effect-send path, RwaSoundSetMixLevels, is only set up in surround: CSoundPlayer::Init 0x1CD200)
    paudio::VoiceSetVolume(s->out, s->volume / 255.0f * s3.gain * RwaHeadroomGain3D() * kHrtfGain);
    paudio::VoiceSetGains(s->out, s3.left, s3.right);
    if (!(s->flags & 0x04))
        paudio::VoiceStopLoop(s->out);
}

void Play(RwaSound *s)
{
    StopVoice(s);
    unsigned frames = 0;
    s->out = RwaWavePlay(s->wave, s->start, (s->flags & 0x04) != 0, &frames);
    if (!s->out)
        return;
    Apply(s);
    s->flags |= 0x02;
    s->next = s_live;
    s_live = s;
    if (Trace())
        fprintf(stderr, "audio: sound %p plays '%s' (%u Hz, %u frames, volume %u, freq %.0f%s)\n", (void *)s,
                (const char *)(size_t)U32(s->wave, 0x04), RwaWaveRate(s->wave), frames, s->volume, s->frequency,
                (s->flags & 0x04) ? ", looped" : "");
}

// $B3_AUDIOPOOL=1: once a second, the game's one-shot voice pool (CSoundPlayer, g_soundMgr.m_player at 0x0040B844:
// 140 CVoice of 0x40 bytes from +4, the free stack's count at +0x2884, refilled by CSoundPlayer::Update 0x1CD620
// from the voices CVoice::IsPlaying 0x1CCDD0 calls stopped): free count, voices held, looped ones, the most held
// waves. CSoundPlayer::Play 0x1CD8D0 returns 0 once the stack is empty, and several callers do not check.
bool PoolLog()
{
    static int on = -1;
    if (on < 0)
        on = getenv("B3_AUDIOPOOL") != NULL;
    return on != 0;
}

void PoolCensus(unsigned frame)
{
    const unsigned char *player = (const unsigned char *)0x0040B844;
    unsigned freeCount = *(const unsigned *)(player + 0x2884);
    struct Name { const char *name; int count, looped; };
    Name names[140];
    int nnames = 0, held = 0, looped = 0;
    for (int i = 0; i < 0x8C; i++) {
        const unsigned char *v = player + 4 + i * 0x40;
        const RwaSound *s = *(RwaSound *const *)(v + 0x0C);
        unsigned char type = v[0x34], fl = v[0x37];
        bool playing;
        if (type == 2)
            playing = (fl & 8) != 0;
        else if (fl & 0x40)
            playing = (fl & 0x80) != 0;
        else
            playing = s && (s->flags & 2);
        if (!playing && !(fl & 1))
            continue;
        held++;
        bool lp = (fl & 0x40) != 0;
        looped += lp;
        static char unnamed[256][16];   // no wave: "?<type>/<flags>"
        const char *nm = s && s->wave ? (const char *)(size_t)U32(s->wave, 0x04) : unnamed[fl];
        if (!(s && s->wave))
            snprintf(unnamed[fl], sizeof unnamed[fl], "?t%u/f%02X%s", type, fl, s && (s->flags & 2) ? "p" : "");
        int k = 0;
        while (k < nnames && strcmp(names[k].name, nm))
            k++;
        if (k == nnames)
            names[nnames++] = {nm, 0, 0};
        names[k].count++;
        names[k].looped += lp;
    }
    fprintf(stderr, "audiopool: frame %u free %u held %d looped %d live %d:", frame, freeCount, held, looped,
            [] { int n = 0; for (RwaSound *s = s_live; s; s = s->next) n++; return n; }());
    for (int pass = 0; pass < 8 && nnames; pass++) {
        int best = 0;
        for (int k = 1; k < nnames; k++)
            if (names[k].count > names[best].count)
                best = k;
        fprintf(stderr, " %s x%d%s", names[best].name, names[best].count, names[best].looped ? "L" : "");
        names[best] = names[--nnames];
    }
    fprintf(stderr, "\n");
}

} // namespace

unsigned RwaWaveRate(const unsigned char *w) { return w ? U32(w, 0x2C) : 0; }

paudio::Voice *RwaWavePlay(const unsigned char *w, unsigned startFrame, bool loop, unsigned *framesOut)
{
    if (!w || !U32(w, 0x20))
        return NULL;
    unsigned rate = U32(w, 0x2C), bytes = U32(w, 0x34);
    int bits = w[0x38], channels = w[0x39] > 1 ? 2 : 1;
    const unsigned char *data = (const unsigned char *)(size_t)U32(w, 0x20);
    std::vector<int16_t> pcm;
    uint32_t frames;
    if (bits == 16) {
        frames = bytes / (2 * channels);
        pcm.assign((const int16_t *)data, (const int16_t *)data + (size_t)frames * channels);
    } else if (bits == 8) {
        frames = bytes / channels;
        pcm.resize((size_t)frames * channels);
        for (size_t i = 0; i < pcm.size(); i++)
            pcm[i] = (int16_t)((data[i] - 128) << 8);
    } else if (bits == 4) {   // Xbox ADPCM
        frames = paudio::XboxAdpcmFrames(bytes, channels);
        pcm.resize((size_t)frames * channels);
        frames = paudio::XboxAdpcmDecode(data, bytes, channels, pcm.data());
    } else {
        static int warned;
        if (!warned++)
            fprintf(stderr, "deburn3: audio: wave format with %d bits not supported\n", bits);
        return NULL;
    }
    uint32_t skip = startFrame < frames ? startFrame : 0;
    paudio::Voice *v = paudio::VoiceCreate(channels, rate ? rate : 22050);
    // The volume dial (pc-port.md "Separate volumes"): every wave is GAME AUDIO except the Crash FM station idents,
    // sound\Ident0..9.awd (one wave each, named "ident"), which the music player plays between songs on a pool voice
    // at its music level (CMusicPlayerImpl::LoadIdentBank 0x1543B0 loads the bank, PlayIdent 0x154270 plays it): the
    // ANNOUNCER dial, with the DJ.
    const char *name = (const char *)(size_t)U32(w, 0x04);
    if (name && !_stricmp(name, "ident"))
        paudio::VoiceSetCategory(v, paudio::CAT_SPEECH);
    paudio::VoiceQueue(v, pcm.data() + (size_t)skip * channels, frames - skip, 0, loop);
    if (framesOut)
        *framesOut = frames;
    return v;
}

extern "C" {

// RW 0x001FAFA0 RwaSoundCreate
// RwaSoundCreate: a stopped sound with RenderWare's defaults (its constructor 0x1FB000).
int RwaSoundCreate(int, int, int, int, int)
{
    RwaSound *s = (RwaSound *)calloc(1, sizeof(RwaSound));
    s->b84 = 0x7F;
    s->b87 = 0x7F;
    s->b88 = 0x7F;
    s->flags = 0;
    s->frequency = 22050.0f;
    s->volume = 0xFF;
    s->minDistance = 1.0f;
    s->maxDistance = 10000.0f;
    return (int)(size_t)s;
}

// RW 0x001FB140 RwSoundSetCallback
// RwaSoundSetWave: the wave the sound plays; its rate becomes the sound's frequency unless the frequency is
// fixed (0x20).
void RwSoundSetCallback(void *sound, void *wave)
{
    RwaSound *s = (RwaSound *)sound;
    s->wave = (unsigned char *)wave;
    if (wave && !(s->flags & 0x20))
        s->frequency = (float)U32(s->wave, 0x2C);
}

// RW 0x001FB100 RwSoundStop
// RwaSoundPlay / Stop: play = 1 starts the sound (RenderWare play state 0), 0 stops it (state 1).
void RwSoundStop(void *sound, int play)
{
    RwaSound *s = (RwaSound *)sound;
    if (play) {
        s->startTime = s_time;
        Play(s);
    } else {
        StopVoice(s);
    }
}

// RW 0x001F5810 AudioBeginFrame
void AudioBeginFrame() {}

// RW 0x001F5840 AudioEndFrame
// Applies the sounds' fields to their voices and retires the finished ones (called once a frame by the game).
void AudioEndFrame()
{
    s_time++;
    for (RwaSound *s = s_live, *next; s; s = next) {
        next = s->next;
        paudio::Done d[4];
        bool finished = false;
        while (int n = paudio::VoicePollDone(s->out, d, 4))
            finished = finished || n > 0;
        if (finished && !paudio::VoiceQueued(s->out))
            StopVoice(s);
        else
            Apply(s);
    }
    if (Rwa3DLog() && s_time % 60 == 0) {   // $B3_AUDIO3DLOG: once a second, every live sound's 3D values
        float lp[3];
        Rwa3DListenerPos(lp);
        fprintf(stderr, "audio3d: frame %u listener (%.1f %.1f %.1f)\n", s_time, lp[0], lp[1], lp[2]);
        for (RwaSound *s = s_live; s; s = s->next) {
            Rwa3D s3;
            bool is3d = Rwa3DCompute(s->pos, s->vel, s->minDistance, s->maxDistance, &s3);
            fprintf(stderr, "audio3d:   sound '%s' vol %u %s pos (%.1f %.1f %.1f) d %.1f [%.0f..%.0f] gain %.3f "
                    "L %.2f R %.2f pitch %.3f\n", (const char *)(size_t)U32(s->wave, 0x04), s->volume,
                    is3d ? "3d" : "2d", s->pos[0], s->pos[1], s->pos[2], s3.distance, s->minDistance,
                    s->maxDistance, s3.gain, s3.left, s3.right, s3.pitch);
        }
    }
    if (PoolLog() && s_time % 60 == 0)
        PoolCensus(s_time);
    RwaVoicesUpdate();
    RwaStreamsUpdate();
}

} // extern "C"
