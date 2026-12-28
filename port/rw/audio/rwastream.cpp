// PC port: RenderWare Audio streams (.rws: the title-screen music tracks\_femain.rws, the crash music
// tracks\crash<n>.rws and the tracks' own CRASH<n>.RWS) on the port mixer. Plain C++ for the port build only.
//
// The original (RW 0x1F9050..0x1F9710 the API, 0x200200..0x202610 the engine) builds a graph of RenderWare Audio
// objects per stream (a file source, a decoder per layer, a voice per layer) that a worker thread runs under the
// semaphore at 0x76411C; the API functions only post commands into a block at stream+0x15C (flags at +0: 4 open,
// 8 request, 0x10 layer levels, 0x20 volume, 0x40 loop, 0x80 play state) and read results back. The port keeps the
// API, its query blocks and the state numbers the game sees, and replaces the graph by a reader thread that feeds
// one mixer voice per layer.
//
// States (RwStreamGetState, stream+0x234, computed by 0x200540 / 0x2004B0 / 0x200340 from the engine stage at
// +0xEC+8 and the requested play state at +0xEC+0x38):
//   9 idle (no file; engine stage 6), 2 opening (stages 2-4), and with a file open (stage 5):
//   requested 1 (stop):    3 stopped (8 while the voices stop);
//   requested 3 (prepare): 5 prepared / paused (4 while buffering);
//   requested 2 (play):    6 playing, 3 again once every voice has played out (7: a voice starved).
// The game (CStreamVoice / CFeStreamVoice, src/cg1/audio/audioengine.cpp) opens at 9, requests a start position
// at 3, prepares, and plays from 5.
//
// File format (little-endian on the Xbox disc; docs/research/xbox-platform.md "RenderWare Audio streams"):
//   chunk 0x80D (the stream) { chunk 0x80E (header) { ... }, chunk 0x80F (data) }, each chunk = id, size,
//   library version. Header (from its start, 0x18 in the file): +0x20 segments, +0x28 layers, +0x50 the stream
//   name (16 bytes); from +0x60: per segment 0x20 bytes (+0x18 data size, +0x1C data offset), per segment and
//   layer the usable bytes (4), segment UUIDs (16), segment names (16); per layer 0x28 bytes (+0x20 the layer's
//   bytes per interleave block, +0x24 its offset in the block), per layer 0x30 bytes of format (+0x00 rate,
//   +0x08 usable bytes, +0x0C bits, +0x0D channels, +0x1C codec UUID), layer UUIDs, layer names. The data
//   interleaves the layers in blocks: layer i's bytes [k * b, (k + 1) * b) sit at data + seg offset +
//   k * sum(b) + off(i), with b its block size and off(i) its offset.
//   Every stream on the disc is 16-bit PCM (codec UUID D01BD217-3587-4EED-B9D9-B8E86EA9B995), stereo,
//   _femain 44.1 kHz in one layer, the crash music 32 kHz in two layers (the normal and the slow-motion mix,
//   played on two voices the game fades between).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <windows.h>

#include <vector>

#include "rwaudio.h"

#include <port/disc.h>
// this file's `FILE *` members are PortVf handles (a plain file or a file inside the disc image)
#define fread PortVfread
#define fseek PortVfseek
#define fclose PortVfclose

extern "C" const char *PortMapPath(const char *in, char *out);   // port/platform/xapi.cpp

namespace {

bool Trace()
{
    static int on = -1;
    if (on < 0)
        on = getenv("B3_AUDIOLOG") != NULL;
    return on != 0;
}

const unsigned char kPcmGuid[16] = {0x17, 0xD2, 0x1B, 0xD0, 0x87, 0x35, 0xED, 0x4E,
                                    0xB9, 0xD9, 0xB8, 0xE8, 0x6E, 0xA9, 0xB9, 0x95};
const unsigned kStreamMagic = 0x54535752;   // 'RWST'
const unsigned kVoiceMagic = 0x56535752;    // 'RWSV'
const int kMaxLayers = 8;
const uint32_t kBufferFrames = 4096;        // one mixer buffer
const int kQueueAhead = 6;                  // buffers kept queued per voice (~0.55 s at 44.1 kHz)
const float kStreamHeadroom = 1.0f;         // 0 mB (see ApplyLevels)

struct RwaStream;

// A stream's output voice as RwStreamGetVoice hands it out; the game routes it to one of its path voices
// (RwaVoiceSetMixLevels) and reads its "wave" (RwaVoiceGetWave, +0xA4), whose format at +0x10 RwaWaveGetSamplesFromBytes converts bytes with.
struct RwaStreamVoice {
    unsigned magic;
    RwaStream *stream;
    int layer;
    int pathVoice;                 // the game's path voice (0 = unrouted: silent)
    unsigned char pad10[0xA4 - 0x10];
    unsigned char *wave;           // +0xA4 = fakeWave
    unsigned char fakeWave[0x40];  // +0x10 format: +0x00 rate, +0x04 codec, +0x08 size, +0x0C bits, +0x0D channels
};
static_assert(offsetof(RwaStreamVoice, wave) == 0xA4, "RwaStreamVoice layout");

struct Layer {
    unsigned rate, channels, bits;
    unsigned blockBytes, blockOffset;   // bytes of this layer per interleave block, offset in the block
    unsigned usable;                    // usable bytes in segment 0
    char name[17];
    // playback (reader thread + game thread, under s_lock)
    paudio::Voice *out;
    uint64_t queuedFrames;              // frames queued since the last start (position of the reader)
    uint64_t startFrame;                // position the queue started from
    bool ended;                         // reader reached the end (not looping)
    float level;                        // RwStreamSetVoiceLevel
    RwaStreamVoice voice;
    unsigned frames() const { return usable / (channels * (bits / 8)); }
};

struct Segment {
    unsigned size, offset;
};

struct RwaStream {
    unsigned magic;
    int state;                       // what RwStreamGetState reports
    int requested;                   // requested play state (1 stop, 2 play, 3 prepare)
    bool loop;                       // RwaStreamSetLooped
    float volume;
    int segment;                     // the request's segment and start frame
    unsigned startFrame;
    char path[260];
    FILE *file;
    unsigned dataStart;
    unsigned blockStride;            // bytes of every layer per interleave block
    int segCount;
    Segment seg[4];
    int layerCount;
    Layer layer[kMaxLayers];
    RwaStream *next;
};

CRITICAL_SECTION s_lock;
RwaStream *s_streams;
HANDLE s_thread;

struct Lock {
    Lock() { EnterCriticalSection(&s_lock); }
    ~Lock() { LeaveCriticalSection(&s_lock); }
};

void Init()
{
    static LONG once;
    if (!InterlockedExchange(&once, 1))
        InitializeCriticalSection(&s_lock);
}

inline unsigned U32(const unsigned char *p, unsigned off) { return *(const unsigned *)(p + off); }

bool ParseHeader(RwaStream *s, const unsigned char *f, unsigned size)
{
    if (size < 0x60 || U32(f, 0) != 0x80D || U32(f, 0xC) != 0x80E)
        return false;
    unsigned hsize = U32(f, 0x10);
    const unsigned char *h = f + 0x18;
    if (0x18 + hsize + 12 > size || U32(f, 0x18 + hsize) != 0x80F)
        return false;
    s->dataStart = 0x18 + hsize + 12;
    int nseg = (int)U32(h, 0x20), nlay = (int)U32(h, 0x28);
    if (nseg < 1 || nseg > 4 || nlay < 1 || nlay > kMaxLayers)
        return false;
    unsigned o = 0x60;
    for (int i = 0; i < nseg; i++, o += 0x20) {
        s->seg[i].size = U32(h, o + 0x18);
        s->seg[i].offset = U32(h, o + 0x1C);
    }
    for (int i = 0; i < nseg; i++)
        for (int l = 0; l < nlay; l++, o += 4)
            if (i == 0)
                s->layer[l].usable = U32(h, o);
    o += 32 * nseg;   // segment UUIDs and names
    s->blockStride = 0;
    for (int l = 0; l < nlay; l++, o += 0x28) {
        s->layer[l].blockBytes = U32(h, o + 0x20);
        s->layer[l].blockOffset = U32(h, o + 0x24);
        s->blockStride += s->layer[l].blockBytes;
    }
    for (int l = 0; l < nlay; l++, o += 0x30) {
        Layer &L = s->layer[l];
        L.rate = U32(h, o);
        L.bits = h[o + 0xC];
        L.channels = h[o + 0xD];
        if (memcmp(h + o + 0x1C, kPcmGuid, 16) || L.bits != 16 || L.channels < 1 || L.channels > 2 ||
            !L.blockBytes || !L.rate) {
            fprintf(stderr, "audio: stream %s layer %d: unsupported format (%u bits, %u channels, codec %02x%02x..)\n",
                    s->path, l, L.bits, L.channels, h[o + 0x1C], h[o + 0x1D]);
            return false;
        }
    }
    o += 16 * nlay;   // layer UUIDs
    for (int l = 0; l < nlay; l++, o += 16) {
        memcpy(s->layer[l].name, h + o, 16);
        s->layer[l].name[16] = 0;
    }
    if (o > hsize)
        return false;
    s->segCount = nseg;
    s->layerCount = nlay;
    return true;
}

void StopVoices(RwaStream *s)
{
    for (int l = 0; l < s->layerCount; l++) {
        Layer &L = s->layer[l];
        if (L.out) {
            paudio::VoiceDestroy(L.out);
            L.out = NULL;
        }
        L.queuedFrames = 0;
        L.ended = false;
    }
}

void CloseFile(RwaStream *s)
{
    StopVoices(s);
    if (s->file)
        fclose(s->file);
    s->file = NULL;
    s->layerCount = 0;
    s->segCount = 0;
}

float PathLevel(const RwaStreamVoice &v);

void ApplyLevels(RwaStream *s)
{
    for (int l = 0; l < s->layerCount; l++) {
        Layer &L = s->layer[l];
        // a stream voice is a 2D DirectSound buffer; its headroom comes from the stream engine's voice descriptor
        // (0x200A70 copies it from the class defaults, which are filled at run time and not read here). The port
        // uses 0 mB, as the game's own music streams set (CAudioStream / CMusicStream: SetHeadroom(0)): with
        // DirectSound's 2D default of 600 mB the title music would sit 6 dB under the EA Trax menu music, where
        // agent 9's measurements had them level (pc-port.md "Audio: the Xbox mix")
        if (L.out)
            paudio::VoiceSetVolume(L.out, s->volume * L.level * PathLevel(L.voice) * kStreamHeadroom);
    }
}

// Starts the layers' voices at the request's position (paused; the reader fills them).
void StartVoices(RwaStream *s)
{
    StopVoices(s);
    for (int l = 0; l < s->layerCount; l++) {
        Layer &L = s->layer[l];
        L.out = paudio::VoiceCreate((int)L.channels, (int)L.rate);
        // every .rws on the disc is music (tracks\_femain.rws, crash1..20.rws, the tracks' CRASH1-3.RWS / MUSIC.RWS):
        // the MUSIC dial (pc-port.md "Separate volumes")
        paudio::VoiceSetCategory(L.out, paudio::CAT_MUSIC);
        paudio::VoiceSetPaused(L.out, true);
        unsigned n = L.frames();
        L.startFrame = n ? s->startFrame % n : 0;
        L.queuedFrames = 0;
        L.ended = false;
    }
    ApplyLevels(s);
}

// Reads `frames` frames of layer l from frame `at` (no wrap) into pcm; returns the frames read.
uint32_t ReadFrames(RwaStream *s, int l, uint64_t at, uint32_t frames, int16_t *pcm)
{
    Layer &L = s->layer[l];
    unsigned fb = L.channels * 2;
    uint64_t byte = at * fb, end = byte + (uint64_t)frames * fb;
    unsigned char *dst = (unsigned char *)pcm;
    while (byte < end) {
        uint64_t block = byte / L.blockBytes;
        unsigned within = (unsigned)(byte % L.blockBytes);
        unsigned n = L.blockBytes - within;
        if (n > end - byte)
            n = (unsigned)(end - byte);
        long off = (long)(s->dataStart + s->seg[0].offset + block * s->blockStride + L.blockOffset + within);
        if (fseek(s->file, off, SEEK_SET) || fread(dst, 1, n, s->file) != n)
            break;
        dst += n;
        byte += n;
    }
    return (uint32_t)((dst - (unsigned char *)pcm) / fb);
}

// The reader: keeps kQueueAhead buffers queued on every voice of every open stream.
void Feed(RwaStream *s)
{
    std::vector<int16_t> pcm(kBufferFrames * 2);
    for (int l = 0; l < s->layerCount; l++) {
        Layer &L = s->layer[l];
        if (!L.out)
            continue;
        paudio::Done d[16];
        while (paudio::VoicePollDone(L.out, d, 16) > 0) {}
        unsigned total = L.frames();
        while (!L.ended && paudio::VoiceQueued(L.out) < kQueueAhead && total) {
            uint64_t pos = L.startFrame + L.queuedFrames;
            uint64_t inFile = s->loop ? pos % total : pos;
            if (inFile >= total) {
                L.ended = true;
                break;
            }
            uint32_t want = kBufferFrames;
            if (inFile + want > total)
                want = (uint32_t)(total - inFile);
            uint32_t got = ReadFrames(s, l, inFile, want, pcm.data());
            if (!got) {
                L.ended = true;
                break;
            }
            paudio::VoiceQueue(L.out, pcm.data(), got, (uint32_t)pos);
            L.queuedFrames += got;
        }
    }
}

// Updates the state the game sees (playing streams turn to 3 once every voice has played out).
void UpdateState(RwaStream *s)
{
    if (!s->file || s->requested != 2 || s->state != 6)
        return;
    for (int l = 0; l < s->layerCount; l++) {
        Layer &L = s->layer[l];
        if (L.out && (!L.ended || paudio::VoiceQueued(L.out)))
            return;
    }
    if (Trace())
        fprintf(stderr, "audio: stream %s played out\n", s->path);
    StopVoices(s);
    s->state = 3;
}

DWORD WINAPI ReaderThread(void *)
{
    for (;;) {
        {
            Lock l;
            for (RwaStream *s = s_streams; s; s = s->next)
                if (s->file) {
                    Feed(s);
                    UpdateState(s);
                }
        }
        Sleep(10);
    }
}

RwaStream *Get(int handle)
{
    RwaStream *s = (RwaStream *)(size_t)handle;
    return s && s->magic == kStreamMagic ? s : NULL;
}

float PathLevel(const RwaStreamVoice &v)
{
    if (!v.pathVoice)
        return 0.0f;
    float level = RwaPathVoiceLevel(v.pathVoice);
    return level < 0 ? 1.0f : level;
}

void SetRequested(RwaStream *s, int st)
{
    if (st == s->requested)   // 0x201CA0: the play state is applied only when it changes
        return;
    int was = s->requested;
    s->requested = st;
    if (!s->file)
        return;
    switch (st) {
    case 1:   // stop
        StopVoices(s);
        s->state = 3;
        break;
    case 3:   // prepare / pause
        if (s->state == 6) {
            for (int l = 0; l < s->layerCount; l++)
                if (s->layer[l].out)
                    paudio::VoiceSetPaused(s->layer[l].out, true);
            s->state = 5;
        } else {
            // 4 (buffering) until AudioEndFrame (RwaStreamsUpdate) has seen the voices filled, as the original's
            // worker reports 4 while it reads ahead. Reporting 5 at once let CSoundMgr::UpdateEngine's
            // CStreamVoice::Update see "prepared" before CFeStreamVoice::Open's case 5 had set the layer
            // count at +0x190: ApplyVolume then looped over an uninitialised count (heap garbage in the port,
            // zero on a freshly booted Xbox) and read off the end of the heap (the title-screen crash).
            StartVoices(s);
            Feed(s);
            s->state = 4;
        }
        break;
    case 2:   // play
        if ((s->state != 5 && s->state != 4) || !s->layer[0].out) {
            StartVoices(s);
            Feed(s);
        }
        for (int l = 0; l < s->layerCount; l++)
            if (s->layer[l].out)
                paudio::VoiceSetPaused(s->layer[l].out, false);
        s->state = 6;
        break;
    }
    if (Trace())
        fprintf(stderr, "audio: stream %s: play state %d -> %d (reports %d)\n", s->path, was, st, s->state);
}

} // namespace

// $B3_AUDIO_NULLSYNC: the reader thread's work, once per Swap on the game's thread (port/xd3d/device.cpp)
void PortRwaStreamPump()
{
    if (s_thread)
        return;
    Lock l;
    for (RwaStream *s = s_streams; s; s = s->next)
        if (s->file) {
            Feed(s);
            UpdateState(s);
        }
}

bool RwaIsStreamVoice(const void *p)
{
    return p && ((const RwaStreamVoice *)p)->magic == kVoiceMagic;
}

void RwaStreamVoiceRoute(void *voice, int pathVoice)
{
    Init();
    Lock l;
    RwaStreamVoice *v = (RwaStreamVoice *)voice;
    v->pathVoice = pathVoice;
    ApplyLevels(v->stream);
}

void RwaStreamsUpdate()
{
    if (!s_streams)
        return;
    Lock l;
    for (RwaStream *s = s_streams; s; s = s->next) {
        ApplyLevels(s);   // the path voices' levels change without a call into the stream
        // buffering -> prepared at the end of the audio frame (after UpdateEngine), so the front end's next
        // CFeStreamVoice::Open poll sees state 5 before the engine update does (see SetRequested)
        if (s->state == 4 && s->requested == 3 && s->file) {
            bool filled = true;
            for (int i = 0; i < s->layerCount; i++)
                if (s->layer[i].out && !s->layer[i].ended && paudio::VoiceQueued(s->layer[i].out) == 0)
                    filled = false;
            if (filled) {
                s->state = 5;
                if (Trace())
                    fprintf(stderr, "audio: stream %s prepared (reports 5)\n", s->path);
            }
        }
    }
}

extern "C" {

// RW 0x001F9050 RwaStreamCreate
// RwaStreamCreate (the class at 0x41B6E0 through 0x1F6050): a stream object on the effects / output chain
// `effects`. Idle (state 9) until a file is opened.
int RwaStreamCreate(int effects, int, int, int, int)
{
    Init();
    RwaStream *s = (RwaStream *)calloc(1, sizeof *s);
    s->magic = kStreamMagic;
    s->state = 9;
    s->requested = 1;   // 0x201EC0 / 0x201E70: a new or reopened stream starts stopped
    s->volume = 1.0f;
    for (int l = 0; l < kMaxLayers; l++) {
        Layer &L = s->layer[l];
        L.level = 1.0f;
        L.voice.magic = kVoiceMagic;
        L.voice.stream = s;
        L.voice.layer = l;
        L.voice.wave = L.voice.fakeWave;
    }
    Lock lk;
    s->next = s_streams;
    s_streams = s;
    // $B3_AUDIO_NULLSYNC (port/audio/mixer.cpp): no reader thread, PortRwaStreamPump feeds the streams from the game's
    // thread at each Swap, so a scripted run is the same every time
    static int s_sync = -1;
    if (s_sync < 0)
        s_sync = getenv("B3_AUDIO_NULLSYNC") && atoi(getenv("B3_AUDIO_NULLSYNC")) ? 1 : 0;
    if (!s_thread && !s_sync)
        s_thread = CreateThread(NULL, 0, ReaderThread, NULL, 0, NULL);
    (void)effects;
    return (int)(size_t)s;
}

// RW 0x001F9350 RwaStreamOpen
// RwaStreamOpen: `desc` (12 dwords, copied to +0x240) names the file: +0x00 the name (the game passes its voice,
// whose first 0x100 bytes are the path), +0x04 1 = by name, +0x08 an optional 7-dword block; 0 closes the file.
// The original posts command 4 and the worker opens it (states 2 .. 3); the port reads the header at once.
void RwaStreamOpen(int handle, int desc)
{
    RwaStream *s = Get(handle);
    if (!s)
        return;
    Lock l;
    CloseFile(s);
    s->requested = 1;
    s->segment = 0;
    s->startFrame = 0;
    s->state = 9;
    const int *d = (const int *)(size_t)desc;
    if (!d)
        return;
    if (d[1] != 1 || !d[0]) {
        fprintf(stderr, "audio: stream open mode %d not supported\n", d[1]);
        return;
    }
    strncpy(s->path, (const char *)(size_t)d[0], sizeof s->path - 1);
    char mapped[MAX_PATH];
    snprintf(mapped, sizeof mapped, "%s", s->path);
    s->file = (FILE *)PortVfopen(s->path, "rb");   // a PortVf handle (port/platform/disc.cpp), not a FILE
    if (!s->file) {
        fprintf(stderr, "audio: stream %s: cannot open %s\n", s->path, mapped);
        return;
    }
    unsigned char head[0x800];
    size_t n = fread(head, 1, sizeof head, s->file);
    if (!ParseHeader(s, head, (unsigned)n)) {
        fprintf(stderr, "audio: stream %s: not a supported RenderWare Audio stream\n", s->path);
        CloseFile(s);
        return;
    }
    for (int i = 0; i < s->layerCount; i++) {
        unsigned char *f = s->layer[i].voice.fakeWave + 0x10;
        *(unsigned *)(f + 0) = s->layer[i].rate;
        *(unsigned *)(f + 8) = s->layer[i].usable;
        f[0xC] = 16;
        f[0xD] = (unsigned char)s->layer[i].channels;
    }
    s->state = 3;
    if (Trace()) {
        fprintf(stderr, "audio: stream %s opened: %d segment(s), %d layer(s):", s->path, s->segCount, s->layerCount);
        for (int i = 0; i < s->layerCount; i++)
            fprintf(stderr, " '%s' %u Hz %u ch %.1f s", s->layer[i].name, s->layer[i].rate, s->layer[i].channels,
                    (double)s->layer[i].frames() / s->layer[i].rate);
        fprintf(stderr, "\n");
    }
}

// RW 0x001F9400 RwStreamGetState
int RwStreamGetState(int handle)
{
    RwaStream *s = Get(handle);
    if (!s)
        return 0;
    Lock l;
    UpdateState(s);
    return s->state;
}

// RW 0x001F93C0 RwStreamSetState
// The requested play state: 1 stop, 2 play, 3 prepare / pause (command 0x80).
void RwStreamSetState(int handle, int st)
{
    RwaStream *s = Get(handle);
    if (!s)
        return;
    Lock l;
    SetRequested(s, st);
}

// RW 0x001F9310 RwaStreamSetLooped
// RwaStreamSetLooped (command 0x40: property 1 of the file source): the front end's _femain loops, a crash's
// music plays once.
void RwaStreamSetLooped(int handle, int loop)
{
    RwaStream *s = Get(handle);
    if (!s)
        return;
    Lock l;
    s->loop = loop != 0;
}

// RW 0x001F9170 RwStreamSetPosition
// The start position (command 8): req->query = {segment, mode (3 = by index), position, unit (1 seconds,
// 2 frames)}. Applied when the stream next starts from stopped.
struct SRwaRequest { int *query; int one; };
void RwStreamSetPosition(int handle, SRwaRequest *req)
{
    RwaStream *s = Get(handle);
    if (!s || !req || !req->query)
        return;
    Lock l;
    const int *q = req->query;
    s->segment = q[1] == 3 ? q[0] : 0;
    if (s->layerCount && q[3] == 1)
        s->startFrame = (unsigned)(*(const float *)&q[2] * s->layer[0].rate);
    else
        s->startFrame = (unsigned)q[2];
}

// RW 0x001F94A0 RwStreamQuery
// q = {segment, mode, out length, unit, out layers}: mode 1 / 2 look the segment up by name / UUID (unused by the
// game; the port answers segment 0), 3 by index. The length is of layer 0 in frames (unit 2) or seconds (unit 1,
// a float); mode becomes 3, layers the layer count.
void RwStreamQuery(int handle, int *q)
{
    RwaStream *s = Get(handle);
    if (!s)
        return;
    Lock l;
    int seg = q[1] == 3 ? q[0] : 0;
    if (!s->layerCount || seg < 0 || seg >= s->segCount) {
        q[1] = 0;
        q[3] = 0;
        q[4] = 0;
        return;
    }
    unsigned frames = s->layer[0].frames();
    q[0] = seg;
    q[1] = 3;
    q[4] = s->layerCount;
    if (q[3] == 1) {
        float sec = (float)frames / (float)s->layer[0].rate;
        memcpy(&q[2], &sec, 4);
    } else {
        q[2] = (int)frames;
    }
}

// RW 0x001F9220 RwStreamGetInfo
// info = {out segment, mode, out position, unit}: the play position in the current segment (unit 1 seconds as
// a float, 2 frames), the segment as its index (mode 3; 1 / 2 would give its name / UUID word). Zeroed unless
// a file is open.
void RwStreamGetInfo(int handle, int *info)
{
    RwaStream *s = Get(handle);
    if (!s)
        return;
    Lock l;
    if (!s->layerCount) {
        info[0] = 0;
        info[2] = 0;
        return;
    }
    Layer &L = s->layer[0];
    uint64_t pos = L.startFrame + (L.out ? paudio::VoicePlayedFrames(L.out) : 0);
    unsigned total = L.frames();
    if (total)
        pos = s->loop ? pos % total : (pos < total ? pos : total);
    if (info[3] == 1) {
        float sec = (float)pos / (float)L.rate;
        memcpy(&info[2], &sec, 4);
    } else if (info[3] == 2) {
        info[2] = (int)pos;
    }
    info[0] = s->segment;
}

// RW 0x001F9670 RwStreamGetVoice
// q = {out voice, layer index, 0}: the layer's output voice.
void RwStreamGetVoice(int handle, int *q)
{
    RwaStream *s = Get(handle);
    if (!s)
        return;
    int i = q[1];
    q[0] = i >= 0 && i < kMaxLayers ? (int)(size_t)&s->layer[i].voice : 0;
}

// RW 0x001F9410 RwStreamSetVoiceLevel
// lv = {layer (-1 = all), linear level} (command 0x10).
void RwStreamSetVoiceLevel(int handle, int *lv)
{
    RwaStream *s = Get(handle);
    if (!s)
        return;
    Lock l;
    if (lv[0] != -1 && (lv[0] < 0 || lv[0] >= kMaxLayers)) {
        // the caller looped past the stream's layers (CStreamVoice::ApplyVolume with an unset count at +0x190)
        static int warned;
        if (!warned++)
            fprintf(stderr, "audio: stream %s: level for layer %d (the game's layer count is unset)\n", s->path,
                    lv[0]);
        return;
    }
    float level;
    memcpy(&level, &lv[1], 4);
    for (int i = 0; i < kMaxLayers; i++)
        if (lv[0] == -1 || lv[0] == i)
            s->layer[i].level = level;
    ApplyLevels(s);
}

// RW 0x001F9460 RwStreamSetPitch
// The stream's linear volume (command 0x20).
void RwStreamSetPitch(int handle, float volume)
{
    RwaStream *s = Get(handle);
    if (!s)
        return;
    Lock l;
    s->volume = volume;
    ApplyLevels(s);
}

// RW 0x0020C280 RwaVoiceGetWave
// RwaVoiceGetWave: +0xA4 of a voice handle (stream voices carry a stand-in wave with their format).
int RwaVoiceGetWave(int voice)
{
    return voice ? *(int *)(size_t)(voice + 0xA4) : 0;
}

// RW 0x001FA7D0 RwaWaveGetSamplesFromBytes
// RwaFormatBytesToFrames: bytes of a wave format (+0x0C bits, +0x0D channels; the original also handles the
// block codecs) as sample frames.
int RwaWaveGetSamplesFromBytes(int format, int bytes)
{
    if (!format)
        return 0;
    const unsigned char *f = (const unsigned char *)(size_t)format;
    unsigned bits = f[0xC] ? f[0xC] : 16, ch = f[0xD] ? f[0xD] : 1;
    unsigned frame = bits * ch / 8;
    return frame ? (int)((unsigned)bytes / frame) : 0;
}

} // extern "C"
