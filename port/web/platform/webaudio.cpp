// Web build: the mixer's output to Web Audio (port/web/shell/webaudio.js; docs/research/pc-port-web.md "Sound: an AudioWorklet").
// A thread of its own calls the mixer (port/audio/mixer.cpp Mix) and writes 48 kHz float stereo into a ring in the
// wasm memory, which an AudioWorkletProcessor on the audio thread reads: no copy through the main thread. While the
// AudioContext is suspended (no user gesture yet) or the page is not draining the ring, the thread follows the wall
// clock and drops what it mixes, like the null output, so the game's voices and streams keep finishing.
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <atomic>

extern "C" int b3_web_audio_start(unsigned ctl, unsigned ring, int frames, int rate);   // webaudio.js

namespace {

const int RING = 16384;        // frames (power of two): 340 ms
const int CHUNK = 128;         // frames mixed at a time (the worklet's quantum: write positions stay multiples of it)
int g_target = 2048;           // ring fill the thread keeps (frames; $B3_WEB_AUDIO_FILL)

alignas(64) int32_t g_ctl[32];
alignas(64) float g_ring[RING * 2];
void (*g_mix)(float *, int);

double NowMs()
{
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}

void SleepMs(double ms)
{
    timespec t;
    t.tv_sec = (time_t)(ms / 1000);
    t.tv_nsec = (long)((ms - t.tv_sec * 1000.0) * 1e6);
    nanosleep(&t, NULL);
}

uint32_t Load(int i) { return (uint32_t)__atomic_load_n(&g_ctl[i], __ATOMIC_SEQ_CST); }
void Store(int i, uint32_t v) { __atomic_store_n(&g_ctl[i], (int32_t)v, __ATOMIC_SEQ_CST); }

void *Thread(void *)
{
    static float buf[CHUNK * 2];
    uint32_t w = 0;
    uint32_t lastBlocks = Load(5);
    double lastChange = NowMs(), t0 = NowMs(), dropped = 0, lastLog = NowMs();
    bool running = false;
    for (;;) {
        double now = NowMs();
        uint32_t blocks = Load(5);
        if (blocks != lastBlocks) {
            lastBlocks = blocks;
            lastChange = now;
        }
        bool r = Load(7) && now - lastChange < 250;   // the worklet's process() is being called
        if (r != running) {
            running = r;
            if (running) {   // start from an empty ring: the worklet's read index is the truth
                w = Load(1);
                Store(0, w);
            } else {
                t0 = now;
                dropped = 0;
            }
            fprintf(stderr, "audio: web output %s\n", running ? "running" : "not running (mixing to nowhere)");
        }
        if (running) {
            uint32_t rd = Load(1);
            uint32_t fill = w - rd;
            if (fill > (uint32_t)RING)   // cannot happen with one producer; resynchronise
                fill = 0, w = rd;
            if (fill < (uint32_t)g_target) {
                g_mix(buf, CHUNK);
                float *dst = &g_ring[(w & (RING - 1)) * 2];
                memcpy(dst, buf, sizeof buf);   // CHUNK divides RING: no wrap inside a chunk
                w += CHUNK;
                Store(0, w);
                continue;
            }
            SleepMs(2);
        } else {
            double due = (now - t0) * 48.0;   // frames the wall clock says are due
            if (dropped + CHUNK <= due) {
                g_mix(buf, CHUNK);
                dropped += CHUNK;
                continue;
            }
            SleepMs(4);
        }
        if (now - lastLog > 30000) {
            lastLog = now;
            fprintf(stderr, "audio: web: %u blocks, %u underruns, fill %d frames\n", Load(5), Load(2),
                    (int)(w - Load(1)));
        }
    }
    return NULL;
}

} // namespace

// mixer.cpp StartSdl: false when there is no page (Node.js)
extern "C" bool B3WebAudioStart(void (*mix)(float *, int))
{
    if (const char *e = getenv("B3_WEB_AUDIO_FILL"))
        if (atoi(e) >= 256 && atoi(e) <= RING - 1024)
            g_target = atoi(e);
    g_mix = mix;
    if (!b3_web_audio_start((unsigned)(uintptr_t)g_ctl, (unsigned)(uintptr_t)g_ring, RING, 48000)) {
        fprintf(stderr, "deburn3: audio: no Web Audio here\n");
        return false;
    }
    pthread_t th;
    if (pthread_create(&th, NULL, Thread, NULL) != 0)
        return false;
    pthread_detach(th);
    fprintf(stderr, "deburn3: audio: Web Audio output (AudioWorklet, ring %d frames, fill %d)\n", RING, g_target);
    return true;
}
