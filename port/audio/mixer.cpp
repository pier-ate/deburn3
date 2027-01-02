// PC port: the audio mixer and its outputs (port/include/port/audio.h). Voices are resampled (linear
// interpolation) into the 31 DirectSound mix bins through each bin's headroom, in blocks of 256 frames at 48 kHz;
// the GP (port/audio/gpfx.cpp) runs the effects image on the bins; the six speakers are downmixed to stereo, scaled
// by the master gain and soft-limited, on SDL3's audio thread or, with no device, on a thread that follows the wall
// clock (the game's clock when it is virtual: NullThread); the mix can also be recorded to a WAV file. One lock guards every voice; owners poll for finished buffers.
#include <port/audio.h>
#include <port/settings.h>
#include <port/window.h>   // PortFrameNumber (the hang watchdog)

#include <windows.h>

#include <SDL3/SDL.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <deque>
#include <vector>

namespace paudio {

namespace {

struct Buffer {
    std::vector<int16_t> pcm;
    uint32_t frames;
    uint32_t token;
    bool loop;
    uint32_t loopStart, loopEnd;
};

} // namespace

struct Voice {
    int channels = 2;
    int rate = 44100;
    std::deque<Buffer> queue;
    std::vector<Done> done;
    double pos = 0;             // source frames into queue.front()
    bool paused = false;
    float volume = 1, pitch = 1;
    int nbins = 2;
    BinGain bins[BIN_MAX_PER_VOICE] = {{BIN_FL, 1.0f}, {BIN_FR, 1.0f}};
    int fxin = -1;              // GP output bin this voice plays (VoiceCreateFxIn), -1 = PCM
    int category = CAT_GAME;    // the volume dial that scales it (an FX-in voice's sources were scaled already)
    uint64_t played = 0;
    bool isRegion = false;      // plays `region` instead of the queue (VoiceCreateRegion)
    Region region;
    bool followsSources = false, hasSource = false;   // FX-in voices, VoiceSetFollowsSources
    Voice *next = nullptr, *prev = nullptr;
};

namespace {

CRITICAL_SECTION s_lock;
bool s_started;
const char *s_kind = "null";
Voice *s_voices;
float s_master = 1.0f;
float s_catGain[CAT_COUNT] = {1.0f, 1.0f, 1.0f};   // the GAME AUDIO / MUSIC / ANNOUNCER dials
float s_lfeGain = 0.0f;         // $B3_AUDIO_LFE
bool s_limit = true;            // $B3_AUDIO_LIMIT=0 turns the limiter off
bool s_stats;                   // $B3_AUDIO_STATS

// the VP bins, the GP output bins (FX-in sources, read one block later) and the speakers of one block
enum { BLOCK = 256 };
float s_binHeadroom[BIN_COUNT];
float s_vp[BIN_COUNT][BLOCK];
float s_gpOut[BIN_COUNT][BLOCK];
float s_gpPrev[BIN_COUNT][BLOCK];
float s_spk[6][BLOCK];
float s_tmpL[BLOCK], s_tmpR[BLOCK];

// $B3_AUDIO_STATS: per-bin sums of squares and peaks over a second
double s_statSq[BIN_COUNT + 3];   // + outL, outR, fxin (the FX-in voices' FL output: the player's engine)
float s_statPeak[BIN_COUNT + 3];
float s_fxinFL[BLOCK];
// each category's share of the speakers, downmixed to stereo as the output is (after its dial, before the master)
float s_catOut[CAT_COUNT][2][BLOCK];
double s_catSq[CAT_COUNT];
float s_catPeak[CAT_COUNT];
uint64_t s_statFrames, s_limited;

// WAV recording of the mix
FILE *s_wav;
uint32_t s_wavBytes;
uint32_t s_wavSinceHeader;

struct Lock {
    Lock() { EnterCriticalSection(&s_lock); }
    ~Lock() { LeaveCriticalSection(&s_lock); }
};

void WavHeader()
{
    uint8_t h[44];
    memcpy(h, "RIFF", 4);
    uint32_t v = 36 + s_wavBytes;
    memcpy(h + 4, &v, 4);
    memcpy(h + 8, "WAVEfmt ", 8);
    v = 16;
    memcpy(h + 16, &v, 4);
    uint16_t w = 1;
    memcpy(h + 20, &w, 2);
    w = 2;
    memcpy(h + 22, &w, 2);
    v = OUT_RATE;
    memcpy(h + 24, &v, 4);
    v = OUT_RATE * 4;
    memcpy(h + 28, &v, 4);
    w = 4;
    memcpy(h + 32, &w, 2);
    w = 16;
    memcpy(h + 34, &w, 2);
    memcpy(h + 36, "data", 4);
    memcpy(h + 40, &s_wavBytes, 4);
    long at = ftell(s_wav);
    fseek(s_wav, 0, SEEK_SET);
    fwrite(h, 1, 44, s_wav);
    fseek(s_wav, at, SEEK_SET);
    fflush(s_wav);
}

inline float Sample(const Buffer &b, int channels, uint32_t frame, int ch)
{
    return b.pcm[(size_t)frame * channels + ch] * (1.0f / 32768.0f);
}

// Removes the front buffer, reporting it done.
void Finish(Voice *v, bool flushed)
{
    v->done.push_back({v->queue.front().token, flushed});
    v->queue.pop_front();
}

// Resamples up to `frames` frames of the voice into l / r (r = l for mono); returns the frames produced (fewer
// when the queue runs dry).
int RenderVoice(Voice *v, float *outL, float *outR, int frames)
{
    double step = (double)v->rate * v->pitch / OUT_RATE;
    if (step <= 0)
        return 0;
    int ch = v->channels;
    int i = 0;
    for (; i < frames && !v->queue.empty(); i++) {
        Buffer &b = v->queue.front();
        uint32_t end = b.frames;
        uint32_t i0 = (uint32_t)v->pos;
        if (i0 >= end) {   // zero-length buffer, or the position ran past the end
            Finish(v, false);
            v->pos = 0;
            i--;
            continue;
        }
        float frac = (float)(v->pos - i0);
        // the next sample: in this buffer, else the first of the next one (a stream split into buffers must
        // interpolate across the join), else this one again
        const Buffer *nb = &b;
        uint32_t i1 = i0 + 1;
        if (i1 >= end) {
            if (b.loop)
                i1 = b.loopStart;
            else if (v->queue.size() > 1 && v->queue[1].frames)
                nb = &v->queue[1], i1 = 0;
            else
                i1 = i0;
        }
        float l0 = Sample(b, ch, i0, 0), l1 = Sample(*nb, ch, i1, 0);
        float l = l0 + (l1 - l0) * frac, r = l;
        if (ch > 1) {
            float r0 = Sample(b, ch, i0, 1), r1 = Sample(*nb, ch, i1, 1);
            r = r0 + (r1 - r0) * frac;
        }
        outL[i] = l;
        outR[i] = r;
        v->pos += step;
        uint32_t loopEnd = b.loopEnd ? b.loopEnd : end;
        if (b.loop && v->pos >= loopEnd) {
            v->pos -= loopEnd - b.loopStart;
            v->played += loopEnd - b.loopStart;
            continue;
        }
        if (v->pos >= end) {
            v->pos -= end;
            v->played += end;
            Finish(v, false);
        }
    }
    return i;
}

inline float RegionSample(const Region &g, size_t i)
{
    return g.bits == 8 ? (g.data[i] - 128) * (1.0f / 128.0f) : ((const int16_t *)g.data)[i] * (1.0f / 32768.0f);
}

// The same for a region voice: returns the frames produced (fewer when it ends in this block).
int RenderRegion(Voice *v, float *outL, float *outR, int frames)
{
    Region &g = v->region;
    double step = (double)v->rate * v->pitch / OUT_RATE;
    int ch = v->channels, i = 0;
    for (; i < frames && g.playing; i++) {
        uint32_t end = g.looping ? g.loopEnd : g.end;
        if (g.pos >= end) {
            if (g.looping && g.loopEnd > g.loopStart) {
                g.pos = g.loopStart + fmod(g.pos - g.loopStart, g.loopEnd - g.loopStart);
            } else {   // a natural end: the position reads 0 from now on (DSOUND 0x2FC1B1)
                g.playing = false;
                g.pos = 0;
                g.ends++;
                break;
            }
        }
        uint32_t i0 = (uint32_t)g.pos, i1 = i0 + 1;
        if (i1 >= end)
            i1 = g.looping ? g.loopStart : i0;
        float frac = (float)(g.pos - i0);
        float l0 = RegionSample(g, (size_t)i0 * ch), l1 = RegionSample(g, (size_t)i1 * ch);
        outL[i] = outR[i] = l0 + (l1 - l0) * frac;
        if (ch > 1) {
            float r0 = RegionSample(g, (size_t)i0 * ch + 1), r1 = RegionSample(g, (size_t)i1 * ch + 1);
            outR[i] = r0 + (r1 - r0) * frac;
        }
        g.pos += step;
    }
    return i;
}

// VP: the voice into its bins, through each bin's headroom.
void MixVoice(Voice *v, int frames)
{
    if (v->paused || (v->followsSources && !v->hasSource))
        return;
    // the category's dial (pc-port.md "Separate volumes"); an FX-in voice plays what its source voices sent to the
    // GP, which their own dial scaled already
    float cat = v->fxin >= 0 ? 1.0f : s_catGain[v->category];
    bool silent = v->volume <= 0 || !v->nbins || cat <= 0;
    const float *l = s_tmpL, *r = s_tmpR;
    int n;
    if (v->fxin >= 0) {
        if (silent)
            return;
        l = r = s_gpPrev[v->fxin];
        n = frames;
    } else {
        // A silent voice still plays on (as an Xbox voice at -100 dB or a 3D voice muted at its max distance does):
        // its position advances and its buffers complete. Skipping it left every one-shot beyond its max distance
        // "playing" for ever, holding one of CSoundPlayer's 140 pool voices; once the pool ran dry
        // CSoundPlayer::Play returned 0 and CB3SoundCrashedTraffic::UpdateVoices 0x142B00 called SetParams on a null voice.
        n = v->isRegion ? RenderRegion(v, s_tmpL, s_tmpR, frames) : RenderVoice(v, s_tmpL, s_tmpR, frames);
        if (silent)
            return;
        if (v->channels < 2)
            r = l;
    }
    for (int k = 0; k < v->nbins; k++) {
        int b = v->bins[k].bin;
        float g = v->volume * cat * v->bins[k].gain * s_binHeadroom[b];
        if (g <= 0)
            continue;
        const float *src = (k & 1) ? r : l;
        float *dst = s_vp[b];
        for (int i = 0; i < n; i++)
            dst[i] += src[i] * g;
        if (s_stats && v->fxin >= 0 && b == BIN_FL)
            for (int i = 0; i < n; i++)
                s_fxinFL[i] += src[i] * g;
        if (s_stats && b < 6 && b != BIN_LFE) {   // the category's share, downmixed as MixBlock does
            const float k2 = 0.70710678f;
            float wl = b == BIN_FL ? 1.0f : b == BIN_FC || b == BIN_BL ? k2 : 0.0f;
            float wr = b == BIN_FR ? 1.0f : b == BIN_FC || b == BIN_BR ? k2 : 0.0f;
            float *cl = s_catOut[v->category][0], *cr = s_catOut[v->category][1];
            for (int i = 0; i < n; i++) {
                cl[i] += src[i] * g * wl;
                cr[i] += src[i] * g * wr;
            }
        }
    }
}

inline float Limit(float x)
{
    // soft knee above -1 dBFS (0.891): transparent below, approaches 1.0 asymptotically
    const float t = 0.891f;
    float a = fabsf(x);
    if (a <= t)
        return x;
    s_limited++;
    float y = t + (1.0f - t) * tanhf((a - t) / (1.0f - t));
    return x < 0 ? -y : y;
}

void Stats(int frames)
{
    for (int b = 0; b < BIN_COUNT; b++)
        for (int i = 0; i < frames; i++) {
            float s = b < 6 ? s_spk[b][i] : s_vp[b][i];
            s_statSq[b] += s * s;
            if (fabsf(s) > s_statPeak[b])
                s_statPeak[b] = fabsf(s);
        }
    for (int i = 0; i < frames; i++) {
        float s = s_fxinFL[i] * s_master;
        s_statSq[BIN_COUNT + 2] += s * s;
        if (fabsf(s) > s_statPeak[BIN_COUNT + 2])
            s_statPeak[BIN_COUNT + 2] = fabsf(s);
    }
    for (int c = 0; c < CAT_COUNT; c++)
        for (int i = 0; i < frames; i++) {
            float l = s_catOut[c][0][i], r = s_catOut[c][1][i];
            s_catSq[c] += 0.5 * ((double)l * l + (double)r * r);
            float p = fabsf(l) > fabsf(r) ? fabsf(l) : fabsf(r);
            if (p > s_catPeak[c])
                s_catPeak[c] = p;
        }
    s_statFrames += frames;
    if (s_statFrames < OUT_RATE)
        return;
    static const char *names[6] = {"FL", "FR", "FC", "LFE", "BL", "BR"};
    char line[1024];
    int o = snprintf(line, sizeof line, "audio-stats:");
    for (int b = 0; b < BIN_COUNT + 3; b++) {
        if (s_statPeak[b] <= 0)
            continue;
        double rms = sqrt(s_statSq[b] / s_statFrames);
        char nm[16];
        if (b < 6)
            snprintf(nm, sizeof nm, "%s", names[b]);
        else if (b < BIN_COUNT)
            snprintf(nm, sizeof nm, "vp%02X", b);
        else
            snprintf(nm, sizeof nm, "%s", b == BIN_COUNT ? "outL" : b == BIN_COUNT + 1 ? "outR" : "fxin");
        o += snprintf(line + o, sizeof line - o, " %s %.1f/%.1f", nm, 20 * log10(rms + 1e-9),
                      20 * log10(s_statPeak[b] + 1e-9));
        if (o > (int)sizeof line - 40)
            break;
    }
    fprintf(stderr, "%s dB rms/peak, limited %llu\n", line, (unsigned long long)s_limited);
    // the volume categories: always printed (-180 = silent), so a dial at 0 shows as its category's silence
    static const char *catNames[CAT_COUNT] = {"game", "music", "speech"};
    o = snprintf(line, sizeof line, "audio-cats:");
    for (int c = 0; c < CAT_COUNT; c++)
        o += snprintf(line + o, sizeof line - o, " %s %.1f/%.1f (dial %.0f%%)", catNames[c],
                      s_catPeak[c] > 0 ? 10 * log10(s_catSq[c] / s_statFrames + 1e-18) : -180.0,
                      s_catPeak[c] > 0 ? 20 * log10(s_catPeak[c]) : -180.0, s_catGain[c] * 100.0f);
    fprintf(stderr, "%s dB rms/peak, master %.0f%%\n", line, s_master * 100.0f);
    memset(s_catSq, 0, sizeof s_catSq);
    memset(s_catPeak, 0, sizeof s_catPeak);
    memset(s_statSq, 0, sizeof s_statSq);
    memset(s_statPeak, 0, sizeof s_statPeak);
    s_statFrames = 0;
    s_limited = 0;
}

void MixBlock(float *out, int frames)
{
    memset(s_vp, 0, sizeof s_vp);
    memset(s_spk, 0, sizeof s_spk);
    memset(s_gpOut, 0, sizeof s_gpOut);
    memset(s_fxinFL, 0, sizeof s_fxinFL);
    if (s_stats)
        memset(s_catOut, 0, sizeof s_catOut);
    {
        Lock l;
        for (Voice *v = s_voices; v; v = v->next)
            v->hasSource = false;
        for (Voice *v = s_voices; v; v = v->next)
            if (v->isRegion && v->region.playing && v->region.output)
                v->region.output->hasSource = true;
        for (Voice *v = s_voices; v; v = v->next)
            MixVoice(v, frames);
        // the VP speaker bins go to the outputs; the GP adds its effects' outputs
        for (int b = 0; b < 6; b++)
            memcpy(s_spk[b], s_vp[b], sizeof(float) * frames);
        float *vp[BIN_COUNT], *gp[BIN_COUNT], *spk[6];
        for (int b = 0; b < BIN_COUNT; b++) {
            vp[b] = s_vp[b];
            gp[b] = s_gpOut[b];
        }
        for (int b = 0; b < 6; b++)
            spk[b] = s_spk[b];
        if (GpLoaded())
            GpProcess(vp, spk, gp, frames);
        memcpy(s_gpPrev, s_gpOut, sizeof s_gpPrev);
    }
    // downmix 5.1 -> stereo (the LFE dropped unless $B3_AUDIO_LFE), master gain, limiter
    const float k = 0.70710678f;
    for (int i = 0; i < frames; i++) {
        float l = s_spk[BIN_FL][i] + k * s_spk[BIN_FC][i] + k * s_spk[BIN_BL][i] + s_lfeGain * s_spk[BIN_LFE][i];
        float r = s_spk[BIN_FR][i] + k * s_spk[BIN_FC][i] + k * s_spk[BIN_BR][i] + s_lfeGain * s_spk[BIN_LFE][i];
        l *= s_master;
        r *= s_master;
        if (s_stats) {
            s_statSq[BIN_COUNT] += l * l;
            s_statSq[BIN_COUNT + 1] += r * r;
            s_statPeak[BIN_COUNT] = fabsf(l) > s_statPeak[BIN_COUNT] ? fabsf(l) : s_statPeak[BIN_COUNT];
            s_statPeak[BIN_COUNT + 1] = fabsf(r) > s_statPeak[BIN_COUNT + 1] ? fabsf(r) : s_statPeak[BIN_COUNT + 1];
        }
        if (s_limit) {
            l = Limit(l);
            r = Limit(r);
        }
        out[i * 2] = l;
        out[i * 2 + 1] = r;
    }
    if (s_stats)
        Stats(frames);
}

void Mix(float *out, int frames)
{
    for (int done = 0; done < frames;) {
        int n = frames - done < BLOCK ? frames - done : BLOCK;
        MixBlock(out + done * 2, n);
        done += n;
    }
    if (s_wav) {
        int16_t tmp[2048];
        for (int i = 0; i < frames * 2;) {
            int n = frames * 2 - i < 2048 ? frames * 2 - i : 2048;
            for (int k = 0; k < n; k++) {
                float s = out[i + k] * 32767.0f;
                tmp[k] = (int16_t)(s > 32767.0f ? 32767 : s < -32768.0f ? -32768 : (int)lrintf(s));
            }
            fwrite(tmp, 2, n, s_wav);
            i += n;
        }
        s_wavBytes += frames * 4;
        s_wavSinceHeader += frames;
        if (s_wavSinceHeader >= OUT_RATE) {   // keep the file valid if the process is killed
            s_wavSinceHeader = 0;
            WavHeader();
        }
    }
}

void SDLCALL SdlCallback(void *, SDL_AudioStream *stream, int additional, int)
{
    static float buf[4096];
    int frames = additional / 8;
    while (frames > 0) {
        int n = frames < 2048 ? frames : 2048;
        Mix(buf, n);
        SDL_PutAudioStreamData(stream, buf, n * 8);
        frames -= n;
    }
}

// The game's clock is virtual (port/xd3d/device.cpp PortQueryPerformanceCounter: $B3_VCLOCK, default on with
// $B3_FPS=0): Swap n is at n / 59.94 s, however fast the host runs. $B3_AUDIO_NULLCLOCK=wall|game overrides
// which clock the null output follows.
bool GameClockVirtual()
{
    if (const char *c = getenv("B3_AUDIO_NULLCLOCK"))   // "wall": the null output follows the wall clock regardless
        return strcmp(c, "wall") != 0;
    const char *v = getenv("B3_VCLOCK");
    const char *f = getenv("B3_FPS");
    return v ? atoi(v) != 0 : (f && atof(f) == 0);
}

// $B3_AUDIO_NULLSYNC=1 (virtual game clock only; agent 28, pc-port.md "High refresh rate"): the null output is mixed
// on the game's thread instead of NullThread, so a scripted run is the same every time: at each Swap up to the game
// time (48000 / 59.94 frames per vertical blank), and while the frame counter stands still (a loading loop polling a
// stream) 256 frames per 64 polls of a voice's completions or per DirectSoundDoWork after the fourth. NullThread's sleeps let the completions land at frames
// that differ run to run, which made two runs of one script part ways before a race even started.
bool s_nullSync;
uint64_t s_syncMixed;
double s_syncStalled;
uint32_t s_syncFrame;
unsigned s_syncPolls;

void SyncMixTo(uint64_t due)
{
    static float buf[4096];
    while (s_syncMixed < due) {
        int n = due - s_syncMixed < 2048 ? (int)(due - s_syncMixed) : 2048;
        Mix(buf, n);
        s_syncMixed += n;
    }
}

void SyncPoll()
{
    uint32_t fr = PortFrameNumber();
    if (fr != s_syncFrame) {
        s_syncFrame = fr;
        s_syncPolls = 0;
    } else if (++s_syncPolls % 64 == 0) {
        s_syncStalled += 256;
    }
    SyncMixTo((uint64_t)(PortVblankNumber() * (OUT_RATE / 59.94) + s_syncStalled));
}
uint32_t s_workFrame;
unsigned s_workCalls;

// The null output consumes the voices at the wall-clock rate, or, when the game's clock is virtual (an unpaced
// scripted run), at the game's rate: 48000 / 59.94 frames per Swap. A one-shot sound then lasts as many game frames
// as on the Xbox; at the wall-clock rate an unpaced race at 250 fps held each one 4x longer and CSoundPlayer's
// 140-voice pool ran far fuller than the game expects. While the frame counter stands still (a loading loop
// waiting on a stream) the mix falls back to the wall clock, so such waits still end.
DWORD WINAPI NullThread(void *)
{
    LARGE_INTEGER f, t0, t;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t0);
    const bool gameClock = GameClockVirtual();
    uint32_t lastFrame = PortFrameNumber();
    LONGLONG lastMove = t0.QuadPart, lastT = t0.QuadPart;
    double stalled = 0;   // output frames added by the wall clock while the game's frames stood still
    uint64_t mixed = 0;
    static float buf[4096];
    for (;;) {
        Sleep(5);
        QueryPerformanceCounter(&t);
        uint64_t due;
        if (gameClock) {
            uint32_t fr = PortFrameNumber();
            if (fr != lastFrame) {
                lastFrame = fr;
                lastMove = t.QuadPart;
            } else if ((double)(t.QuadPart - lastMove) / f.QuadPart > 0.1) {
                stalled += (double)(t.QuadPart - lastT) / f.QuadPart * OUT_RATE;
            }
            due = (uint64_t)(PortVblankNumber() * (OUT_RATE / 59.94) + stalled);   // game time (2 blanks per
                                                                                  // Swap in the 30 Hz mode)
        } else {
            due = (uint64_t)((double)(t.QuadPart - t0.QuadPart) / f.QuadPart * OUT_RATE);
        }
        lastT = t.QuadPart;
        while (mixed < due) {
            int n = due - mixed < 2048 ? (int)(due - mixed) : 2048;
            Mix(buf, n);
            mixed += n;
        }
    }
}

void CloseWav()
{
    if (s_wav) {
        EnterCriticalSection(&s_lock);
        WavHeader();
        fclose(s_wav);
        s_wav = NULL;
        LeaveCriticalSection(&s_lock);
    }
}

#ifdef __EMSCRIPTEN__
extern "C" bool B3WebAudioStart(void (*mix)(float *, int));   // port/web/platform/webaudio.cpp (AudioWorklet ring)
#endif

bool StartSdl()
{
#ifdef __EMSCRIPTEN__
    if (B3WebAudioStart(&Mix)) {
        fprintf(stderr, "deburn3: audio: web output\n");
        return true;
    }
    return false;
#endif
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        fprintf(stderr, "deburn3: audio: SDL_InitSubSystem: %s\n", SDL_GetError());
        return false;
    }
    SDL_AudioSpec spec = {SDL_AUDIO_F32, 2, OUT_RATE};
    SDL_AudioStream *s = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, SdlCallback, NULL);
    if (!s) {
        fprintf(stderr, "deburn3: audio: no output device (%s)\n", SDL_GetError());
        return false;
    }
    SDL_ResumeAudioStreamDevice(s);
    fprintf(stderr, "deburn3: audio: SDL3 output '%s', 48 kHz stereo\n", SDL_GetCurrentAudioDriver());
    return true;
}

// $B3_HANGDUMP=<seconds>: a diagnostic watchdog. When the frame counter has not moved for that long, it prints the
// game thread's EIP and the return-address-looking words of its stack (map them with build/port/deburn3.map).
HANDLE s_gameThread;
DWORD WINAPI HangWatch(void *arg)
{
    DWORD limit = (DWORD)(size_t)arg * 1000;
    uint32_t last = ~0u;
    DWORD since = GetTickCount();
    for (;;) {
        Sleep(250);
        uint32_t f = PortFrameNumber();
        if (f != last) {
            last = f;
            since = GetTickCount();
            continue;
        }
        if (GetTickCount() - since < limit)
            continue;
#if defined(__EMSCRIPTEN__) || defined(PORT_LINUX)
        // no reading of another thread's registers here
        fprintf(stderr, "deburn3: HANG at frame %u\n", f);
        fflush(stderr);
        since = GetTickCount();
        continue;
#else
        SuspendThread(s_gameThread);
        CONTEXT c = {};
        c.ContextFlags = CONTEXT_FULL;
        GetThreadContext(s_gameThread, &c);
        fprintf(stderr, "deburn3: HANG at frame %u: eip %08lX esp %08lX ebp %08lX\n", f, c.Eip, c.Esp, c.Ebp);
        const unsigned char *base = (const unsigned char *)GetModuleHandleA(NULL);
        const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)(base + ((const IMAGE_DOS_HEADER *)base)->e_lfanew);
        DWORD lo = (DWORD)(size_t)base, hi = lo + nt->OptionalHeader.SizeOfImage;
        const DWORD *sp = (const DWORD *)(size_t)c.Esp;
        for (int i = 0; i < 512; i++) {
            DWORD w = 0;
            if (!ReadProcessMemory(GetCurrentProcess(), sp + i, &w, 4, NULL))
                break;
            if (w >= lo && w < hi)
                fprintf(stderr, "deburn3:   [esp+%03X] %08lX\n", i * 4, w);
        }
        // $B3_HANGMEM=<va>:<bytes>[,<va>:<bytes>..] (hex va): those game-data ranges too, as dwords (the state a
        // polling loop waits on; agent 46: the stream pool behind CB3CarAwardPage::Show's loop)
        if (const char *m = getenv("B3_HANGMEM")) {
            for (const char *p = m; *p;) {
                char *e;
                DWORD va = strtoul(p, &e, 16), len = 0;
                if (*e == ':')
                    len = strtoul(e + 1, &e, 0);
                for (DWORD o = 0; o < len; o += 4) {
                    DWORD w = 0;
                    if (!ReadProcessMemory(GetCurrentProcess(), (const void *)(size_t)(va + o), &w, 4, NULL))
                        break;
                    fprintf(stderr, "deburn3:   mem %08lX = %08lX\n", va + o, w);
                }
                p = *e == ',' ? e + 1 : e;
                if (e == p && *p != ',')
                    break;
            }
        }
        fflush(stderr);
        ResumeThread(s_gameThread);
        since = GetTickCount();
#endif
    }
}

} // namespace

const char *Start()
{
    static LONG s_once;
    if (InterlockedExchange(&s_once, 1)) {
        while (!s_started)
            Sleep(1);
        return s_kind;
    }
    InitializeCriticalSection(&s_lock);
    for (int b = 0; b < BIN_COUNT; b++)
        s_binHeadroom[b] = 0.5f;   // DSHEADROOM_DEFAULT: 1 bit on every mix bin
    s_master = (float)PortSettingsGet().volume / 100.0f;   // deburn3.ini volume (percent), $B3_AUDIO_VOLUME (gain)
    // the dials: [audio] game_volume / music_volume / announcer_volume, $B3_AUDIO_GAME / _MUSIC / _ANNOUNCER (gains)
    s_catGain[CAT_GAME] = (float)PortSettingsGet().gameVolume / 100.0f;
    s_catGain[CAT_MUSIC] = (float)PortSettingsGet().musicVolume / 100.0f;
    s_catGain[CAT_SPEECH] = (float)PortSettingsGet().announcerVolume / 100.0f;
    if (const char *v = getenv("B3_AUDIO_LFE"))
        s_lfeGain = (float)atof(v);
    if (const char *v = getenv("B3_AUDIO_LIMIT"))
        s_limit = *v != '0';
    s_stats = getenv("B3_AUDIO_STATS") != NULL;
    if (const char *w = getenv("B3_AUDIO_WAV")) {
        if (*w && (s_wav = fopen(w, "wb")) != NULL) {
            WavHeader();
            fseek(s_wav, 44, SEEK_SET);
            atexit(CloseWav);
            fprintf(stderr, "deburn3: audio: recording the mix to %s\n", w);
        }
    }
    // Unattended runs (scripted input, a frame limit or screenshots) are muted: the null output unless B3_AUDIO=sdl
    // asks for the device. An interactive run plays through SDL3 unless B3_AUDIO=null.
    const char *want = getenv("B3_AUDIO");
    bool scripted = getenv("B3_INPUT") || getenv("B3_FRAMES") || getenv("B3_SCREENSHOT");
    bool device = want && *want ? !strcmp(want, "sdl") : !scripted;
    if (device && StartSdl()) {
        s_kind = "sdl";
    } else {
        s_kind = "null";
        const char *sync = getenv("B3_AUDIO_NULLSYNC");
        s_nullSync = sync && atoi(sync) && GameClockVirtual();
        if (!s_nullSync)
            CreateThread(NULL, 0, NullThread, NULL, 0, NULL);
        fprintf(stderr, "deburn3: audio: null output (voices consumed in %s time%s)\n",
                GameClockVirtual() ? "game" : "real", s_nullSync ? ", mixed on the game's thread" : "");
    }
    if (const char *h = getenv("B3_HANGDUMP")) {
        DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &s_gameThread, 0, FALSE,
                        DUPLICATE_SAME_ACCESS);
        CreateThread(NULL, 0, HangWatch, (void *)(size_t)atoi(h), 0, NULL);
    }
    s_started = true;
    return s_kind;
}

float MillibelsToGain(long mb)
{
    if (mb <= -10000)
        return 0.0f;
    if (mb >= 0)
        return 1.0f;
    return powf(10.0f, mb / 2000.0f);
}

long GainToMillibels(float linear)
{
    if (linear <= 0.00001f)
        return -10000;
    long mb = (long)(2000.0f * log10f(linear));
    return mb > 0 ? 0 : mb < -10000 ? -10000 : mb;
}

namespace {
Voice *Link(Voice *v)
{
    Lock l;
    v->next = s_voices;
    if (s_voices)
        s_voices->prev = v;
    s_voices = v;
    return v;
}
} // namespace

Voice *VoiceCreate(int channels, int rate)
{
    Start();
    Voice *v = new Voice();
    v->channels = channels > 1 ? 2 : 1;
    v->rate = rate > 0 ? rate : 44100;
    return Link(v);
}

Voice *VoiceCreateFxIn(int gpBin)
{
    Start();
    Voice *v = new Voice();
    v->channels = 1;
    v->rate = OUT_RATE;
    v->fxin = gpBin >= 0 && gpBin < BIN_COUNT ? gpBin : 0;
    return Link(v);
}

Voice *VoiceCreateRegion(int channels, int rate)
{
    Start();
    Voice *v = new Voice();
    v->channels = channels > 1 ? 2 : 1;
    v->rate = rate > 0 ? rate : OUT_RATE;
    v->isRegion = true;
    return Link(v);
}

Region *VoiceRegion(Voice *v) { return &v->region; }

void VoiceSetFollowsSources(Voice *v, bool on)
{
    Lock l;
    v->followsSources = on;
}

void SyncDoWork()
{
    if (!s_nullSync)
        return;
    uint32_t fr = PortFrameNumber();
    if (fr != s_workFrame) {
        s_workFrame = fr;
        s_workCalls = 0;
    }
    if (++s_workCalls <= 4)
        return;
    s_syncStalled += 256;
    SyncMixTo((uint64_t)(PortVblankNumber() * (OUT_RATE / 59.94) + s_syncStalled));
}

void VoiceSetMixBins(Voice *v, const BinGain *bins, int count)
{
    Lock l;
    int n = 0;
    for (int i = 0; i < count && n < BIN_MAX_PER_VOICE; i++) {
        if (bins[i].bin < 0 || bins[i].bin >= BIN_COUNT)
            continue;
        v->bins[n] = bins[i];
        if (v->bins[n].gain < 0)
            v->bins[n].gain = 0;
        n++;
    }
    v->nbins = n;
}

void MixerLock()
{
    Start();
    EnterCriticalSection(&s_lock);
}

void MixerUnlock() { LeaveCriticalSection(&s_lock); }

void SetBinHeadroom(int bin, int bits)
{
    if (bin < 0 || bin >= BIN_COUNT)
        return;
    Start();
    bits = bits < 0 ? 0 : bits > 7 ? 7 : bits;
    Lock l;
    s_binHeadroom[bin] = 1.0f / (float)(1 << bits);
}

void VoiceDestroy(Voice *v)
{
    if (!v)
        return;
    Lock l;
    if (v->prev)
        v->prev->next = v->next;
    else
        s_voices = v->next;
    if (v->next)
        v->next->prev = v->prev;
    for (Voice *o = s_voices; o; o = o->next)
        if (o->region.output == v)
            o->region.output = nullptr;
    delete v;
}

void VoiceSetFormat(Voice *v, int channels, int rate)
{
    Lock l;
    v->channels = channels > 1 ? 2 : 1;
    if (rate > 0)
        v->rate = rate;
}

void VoiceQueue(Voice *v, const int16_t *pcm, uint32_t frames, uint32_t token, bool loop, uint32_t loopStart,
                uint32_t loopEnd)
{
    Buffer b;
    b.pcm.assign(pcm, pcm + (size_t)frames * (v->channels));
    b.frames = frames;
    b.token = token;
    b.loop = loop && frames > 0;
    b.loopStart = loopStart < frames ? loopStart : 0;
    b.loopEnd = loopEnd > b.loopStart && loopEnd <= frames ? loopEnd : 0;
    Lock l;
    v->queue.push_back(std::move(b));
}

void VoiceStopLoop(Voice *v)
{
    Lock l;
    for (Buffer &b : v->queue)
        b.loop = false;
}

int VoicePollDone(Voice *v, Done *out, int max)
{
    if (s_nullSync)
        SyncPoll();
    Lock l;
    int n = (int)v->done.size() < max ? (int)v->done.size() : max;
    for (int i = 0; i < n; i++)
        out[i] = v->done[i];
    v->done.erase(v->done.begin(), v->done.begin() + n);
    return n;
}

void VoiceFlush(Voice *v)
{
    Lock l;
    while (!v->queue.empty())
        Finish(v, true);
    v->pos = 0;
    v->played = 0;
}

void VoiceSetPaused(Voice *v, bool paused)
{
    Lock l;
    v->paused = paused;
}

void VoiceSetVolume(Voice *v, float linear)
{
    Lock l;
    v->volume = linear < 0 ? 0 : linear;
}

void VoiceSetGains(Voice *v, float left, float right)
{
    BinGain b[2] = {{BIN_FL, left}, {BIN_FR, right}};
    VoiceSetMixBins(v, b, 2);
}

void VoiceSetCategory(Voice *v, int category)
{
    if (!v || category < 0 || category >= CAT_COUNT)
        return;
    Lock l;
    v->category = category;
}

void SetCategoryGain(int category, float gain)
{
    if (category < 0 || category >= CAT_COUNT)
        return;
    s_catGain[category] = gain < 0 ? 0 : gain;   // read every block; a float store needs no lock
}

void VoiceSetPitch(Voice *v, float ratio)
{
    Lock l;
    v->pitch = ratio > 0 ? ratio : 0;
}

int VoiceQueued(Voice *v)
{
    Lock l;
    return (int)v->queue.size();
}

uint64_t VoicePlayedFrames(Voice *v)
{
    Lock l;
    return v->played + (uint64_t)v->pos;
}

bool VoiceActive(Voice *v)
{
    Lock l;
    return !v->paused && !v->queue.empty();
}

// ---- Xbox IMA ADPCM

namespace {
const int kIndexTable[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};
const int kStepTable[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
    107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
    876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871,
    5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623,
    27086, 29794, 32767};

inline int16_t Step(int nibble, int &pred, int &index)
{
    int step = kStepTable[index];
    int diff = step >> 3;
    if (nibble & 1) diff += step >> 2;
    if (nibble & 2) diff += step >> 1;
    if (nibble & 4) diff += step;
    if (nibble & 8) pred -= diff; else pred += diff;
    pred = pred < -32768 ? -32768 : pred > 32767 ? 32767 : pred;
    index += kIndexTable[nibble];
    index = index < 0 ? 0 : index > 88 ? 88 : index;
    return (int16_t)pred;
}
} // namespace

uint32_t XboxAdpcmDecode(const uint8_t *src, uint32_t bytes, int channels, int16_t *out)
{
    const uint32_t block = 36u * channels;
    uint32_t blocks = bytes / block;
    for (uint32_t b = 0; b < blocks; b++, src += block, out += 64 * channels) {
        for (int c = 0; c < channels; c++) {
            const uint8_t *h = src + 4 * c;
            int pred = (int16_t)(h[0] | h[1] << 8);
            int index = h[2] > 88 ? 88 : h[2];
            out[c] = (int16_t)pred;
            // 32 data bytes per channel, interleaved in 4-byte groups; low nibble first. The header sample is
            // sample 0, the next 63 nibbles samples 1..63 (64 samples per block; the last nibble is unused).
            int n = 1;
            for (int g = 0; g < 8 && n < 64; g++) {
                const uint8_t *d = src + 4 * channels + (g * channels + c) * 4;
                for (int k = 0; k < 4 && n < 64; k++) {
                    out[n++ * channels + c] = Step(d[k] & 15, pred, index);
                    if (n < 64)
                        out[n++ * channels + c] = Step(d[k] >> 4, pred, index);
                }
            }
        }
    }
    return blocks * 64;
}

} // namespace paudio

// The master volume setting (port/include/port/settings.h), live: the mix reads s_master every block.
void PortAudioSetMasterVolume(float gain) { paudio::s_master = gain < 0 ? 0 : gain; }
// The GAME AUDIO / MUSIC / ANNOUNCER dials (a paudio::Category), live.
void PortAudioSetCategoryVolume(int category, float gain) { paudio::SetCategoryGain(category, gain); }

// port/xd3d/device.cpp, after each counted Swap: $B3_AUDIO_NULLSYNC's mix up to the game time
void PortAudioSyncFrame()
{
    if (!paudio::s_nullSync)
        return;
    paudio::SyncPoll();
}
