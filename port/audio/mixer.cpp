// PC port: the audio mixer and its outputs (port/include/port/audio.h). Voices are mixed with linear-interpolation
// resampling into 48 kHz stereo float, on SDL3's audio thread or, with no device, on a thread that follows the wall
// clock; the mix can also be recorded to a WAV file. One lock guards every voice; owners poll for finished buffers.
#include <port/audio.h>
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
    float volume = 1, left = 1, right = 1, pitch = 1;
    uint64_t played = 0;
    Voice *next = nullptr, *prev = nullptr;
};

namespace {

CRITICAL_SECTION s_lock;
bool s_started;
const char *s_kind = "null";
Voice *s_voices;
float s_master = 1.0f;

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

void MixVoice(Voice *v, float *out, int frames)
{
    if (v->paused)
        return;
    double step = (double)v->rate * v->pitch / OUT_RATE;
    if (step <= 0)
        return;
    float gl = v->volume * v->left * s_master, gr = v->volume * v->right * s_master;
    int ch = v->channels;
    for (int i = 0; i < frames && !v->queue.empty(); i++) {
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
        out[i * 2] += l * gl;
        out[i * 2 + 1] += r * gr;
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
}

void Mix(float *out, int frames)
{
    memset(out, 0, sizeof(float) * 2 * frames);
    {
        Lock l;
        for (Voice *v = s_voices; v; v = v->next)
            MixVoice(v, out, frames);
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

DWORD WINAPI NullThread(void *)
{
    LARGE_INTEGER f, t0, t;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t0);
    uint64_t mixed = 0;
    static float buf[4096];
    for (;;) {
        Sleep(5);
        QueryPerformanceCounter(&t);
        uint64_t due = (uint64_t)((double)(t.QuadPart - t0.QuadPart) / f.QuadPart * OUT_RATE);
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

bool StartSdl()
{
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        fprintf(stderr, "b3port: audio: SDL_InitSubSystem: %s\n", SDL_GetError());
        return false;
    }
    SDL_AudioSpec spec = {SDL_AUDIO_F32, 2, OUT_RATE};
    SDL_AudioStream *s = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, SdlCallback, NULL);
    if (!s) {
        fprintf(stderr, "b3port: audio: no output device (%s)\n", SDL_GetError());
        return false;
    }
    SDL_ResumeAudioStreamDevice(s);
    fprintf(stderr, "b3port: audio: SDL3 output '%s', 48 kHz stereo\n", SDL_GetCurrentAudioDriver());
    return true;
}

// $B3_HANGDUMP=<seconds>: a diagnostic watchdog. When the frame counter has not moved for that long, it prints the
// game thread's EIP and the return-address-looking words of its stack (map them with build/port/b3port.map).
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
        SuspendThread(s_gameThread);
        CONTEXT c = {};
        c.ContextFlags = CONTEXT_FULL;
        GetThreadContext(s_gameThread, &c);
        fprintf(stderr, "b3port: HANG at frame %u: eip %08lX esp %08lX ebp %08lX\n", f, c.Eip, c.Esp, c.Ebp);
        const unsigned char *base = (const unsigned char *)GetModuleHandleA(NULL);
        const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)(base + ((const IMAGE_DOS_HEADER *)base)->e_lfanew);
        DWORD lo = (DWORD)(size_t)base, hi = lo + nt->OptionalHeader.SizeOfImage;
        const DWORD *sp = (const DWORD *)(size_t)c.Esp;
        for (int i = 0; i < 512; i++) {
            DWORD w = 0;
            if (!ReadProcessMemory(GetCurrentProcess(), sp + i, &w, 4, NULL))
                break;
            if (w >= lo && w < hi)
                fprintf(stderr, "b3port:   [esp+%03X] %08lX\n", i * 4, w);
        }
        fflush(stderr);
        ResumeThread(s_gameThread);
        since = GetTickCount();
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
    if (const char *v = getenv("B3_AUDIO_VOLUME"))
        s_master = (float)atof(v);
    if (const char *w = getenv("B3_AUDIO_WAV")) {
        if (*w && (s_wav = fopen(w, "wb")) != NULL) {
            WavHeader();
            fseek(s_wav, 44, SEEK_SET);
            atexit(CloseWav);
            fprintf(stderr, "b3port: audio: recording the mix to %s\n", w);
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
        CreateThread(NULL, 0, NullThread, NULL, 0, NULL);
        fprintf(stderr, "b3port: audio: null output (voices consumed in real time)\n");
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

Voice *VoiceCreate(int channels, int rate)
{
    Start();
    Voice *v = new Voice();
    v->channels = channels > 1 ? 2 : 1;
    v->rate = rate > 0 ? rate : 44100;
    Lock l;
    v->next = s_voices;
    if (s_voices)
        s_voices->prev = v;
    s_voices = v;
    return v;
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
    Lock l;
    v->left = left < 0 ? 0 : left;
    v->right = right < 0 ? 0 : right;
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
