// PC port, browser build: the WebGPU render thread (docs/research/pc-port-web.md "WebGPU backend").
//
// Owns the adapter, device, queue and the canvas's surface. RenderThreadEntry starts the asynchronous adapter / device
// requests and returns to the thread's event loop (the pthread then calls emscripten_exit_with_live_runtime); once the
// device exists it runs Tick once per requestAnimationFrame: it executes the command stream the game thread wrote
// (wgpu_protocol.h) up to and including one CMD_PRESENT, so a frame's draws are encoded, submitted and presented in one
// task, as a WebGPU canvas requires.
//
// This is vk_backend.cpp's job in WebGPU terms. Differences that matter:
// - One bind group layout per cube mask (viewDimension is part of the layout), uniform buffers bound with dynamic
//   offsets into one big upload ring (vertex, index and uniform data of a draw are one writeBuffer).
// - No clear-attachment-rect: a full-target clear before the first draw of a pass becomes the pass's loadOp; any other
//   clear is a full-screen triangle inside a scissor (wgpu_wgsl.h WgslClearPS).
// - No sscaled vertex formats and strict attribute alignment: such attributes (and streams whose stride is not a
//   multiple of 4) are repacked on the CPU into float32 attributes appended to the vertex.
// - Colour and depth attachments must be the same size: a larger / smaller depth buffer is replaced by a scratch one.
// - Triangle fans are rewritten into a triangle list; strips with indices need the strip index format in the pipeline.
// - BC textures are decoded to BGRA8 on upload when the device has no texture-compression-bc.
#include "wgpu_bc.h"
#include "wgpu_protocol.h"
#include "wgpu_wgsl.h"

#include <emscripten/atomic.h>
#include <emscripten/emscripten.h>
#include <emscripten/eventloop.h>
#include <emscripten/html5.h>
#include <emscripten/threading.h>
#include <webgpu/webgpu.h>

#include <math.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <algorithm>
#include <atomic>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace gfx {
namespace webgpu {

Shared *g_shared = NULL;

namespace {

const uint32_t kVsBytes = 3520, kPsBytes = 544;               // XVSConstants / XPSConstants
const uint32_t kVsAligned = 3584, kPsAligned = 768;            // rounded to 256 (minUniformBufferOffsetAlignment)
const uint64_t kRingBytes = 64ull << 20;
const uint32_t kMaxSlots = 8;                                  // maxVertexBuffers
const uint32_t kQueryBuffers = 4;
const uint32_t kUpBytes = 8u << 20;                           // (wb8) the CPU side of one upload batch

inline WGPUStringView SV(const char *s) { WGPUStringView v; v.data = s; v.length = s ? strlen(s) : 0; return v; }
inline uint32_t AlignUp(uint32_t v, uint32_t a) { return (v + a - 1) & ~(a - 1); }

// ---- objects ----
struct ShaderRec {
    WGPUShaderModule module;
    uint32_t stage;
    uint32_t cubeMask;   // pixel shaders: bit i = texture i is a cube
    uint32_t uintMask;   // vertex shaders: bit i = register i is read as u32 (NORMPACKED3)
    uint64_t hash;       // (wb9) FNV-1a of the stage and the text: one record per text (the pipeline list's names)
    std::string text;    // (wb9) the WGSL (written to the pipeline list)
    bool game;           // (wb9) made by the game (CMD_CREATE_SHADER): its pipelines may be created asynchronously
};

struct Tex {
    uint64_t uid;
    TextureDesc base, desc;      // as asked / as created
    WGPUTexture tex;
    WGPUTextureView sampled;     // all levels and layers, 2D or cube
    WGPUTextureView attach;      // level 0, layer 0 (render targets and depth buffers)
    WGPUTextureFormat fmt;
    bool depth, cube, decode, stencil, fresh;
    uint32_t usedGen;            // the encoder generation that last used it
};

struct Sampler { WGPUSampler s; uint64_t uid; };

struct PendingClear {
    bool color, depth, stencil;
    double rgba[4];
    float depthValue;
    uint32_t stencilValue;
};

struct QueryJob {
    WGPUBuffer buffer;
    uint32_t count;
    uint32_t slots[kMaxQueries];
    bool busy;
};

struct VLayout {
    uint32_t nbuf;
    struct Buf {
        int stream;            // 0..14, or -1 for the constant stream
        uint32_t srcStride;    // the game's stride
        uint32_t stride;       // the stride in the buffer (>= srcStride when attributes were appended)
        uint32_t extra;        // bytes appended per vertex (converted attributes)
        bool repack;
    } buf[kMaxSlots];
    struct Att {
        uint32_t slot;
        WGPUVertexFormat format;
        uint32_t offset;
        VertexFormat src;      // VF_NONE: a constant default
        uint32_t srcOffset;
        bool conv;
    } att[kMaxAttributes];
};

struct DrawArgs {
    const PipelineState *ps;
    ShaderRec *vs, *fs;
    const uint8_t *vsConst;
    uint32_t vsBytes;
    const uint8_t *psConst;
    uint32_t psBytes;
    const uint8_t *constAttrs;           // 256 bytes or NULL (defaults)
    const uint8_t *streams[kMaxStreams];
    uint32_t streamBytes[kMaxStreams];
    const uint16_t *indices;
    uint32_t vertexCount;
    int32_t baseVertex;
    Tex *tex[kMaxTextures];
    SamplerState smp[kMaxTextures];
    Rect scissor;
    float blend[4];
    uint32_t stencilRef;
    bool hasViewport;
    float viewport[4];
    bool beginQuery;
};

struct Exec {
    Shared *sh;
    WGPUInstance instance;
    WGPUAdapter adapter;
    WGPUDevice device;
    WGPUQueue queue;
    WGPUSurface surface;
    WGPUTextureFormat surfaceFormat;
    uint32_t cfgW, cfgH;
    bool hasBC;
    bool running;

    std::vector<Tex *> tex;
    std::vector<ShaderRec *> shaders;
    WGPUBindGroupLayout bgl[16];
    WGPUPipelineLayout layout[16];
    struct PipeEntry {
        WGPURenderPipeline p;   // NULL: failed, or pending
        bool pending;           // (wb9) an asynchronous creation has not finished
    };
    std::unordered_map<std::string, PipeEntry> pipelines;
    std::unordered_map<uint64_t, Sampler> samplers;
    std::unordered_map<std::string, WGPUBindGroup> bindGroups;
    uint64_t nextUid;

    WGPUBuffer ring;
    uint64_t ringOff;
    std::vector<uint8_t> stage;

    WGPUCommandEncoder enc;
    WGPURenderPassEncoder pass;
    uint32_t encGen;
    Tex *cur[2];                 // requested colour, depth
    Tex *passColor, *passDepth;  // what the open pass renders to (passDepth may be a scratch one)
    Tex *passReqDepth;           // the depth buffer the pass was asked for
    PendingClear pend;
    bool pendAny;
    std::vector<Tex *> dead;
    std::unordered_map<uint64_t, Tex *> scratch;

    Tex *white2D, *whiteCube;
    Tex *post[2];
    ShaderRec *postVS, *resolvePS, *fxaaPS, *casPS, *blitPS, *overlayVS, *overlayPS, *clearPS[4];

    // occlusion queries
    WGPUQuerySet queries;
    WGPUBuffer queryResolve;
    QueryJob jobs[kQueryBuffers];
    uint32_t qCount;                     // queries begun in the current encoder
    uint32_t qSlot[kMaxQueries];
    int openSlot;                        // the gfx slot of the query between BeginQuery and EndQuery (-1 = none)
    bool openBegun, openEnded;
    uint32_t openIndex;
    uint32_t backBufferHandle;
    int errors;

    Tex *lastOut;                        // (wb7) the last presented picture at the surface's size (KeepAlive)
    bool presentedThisTick;

    // (wb8) the draws' ring data is gathered on the CPU and sent with one writeBuffer per kUpBytes / per submit
    // (Firefox pays an IPC message per writeBuffer); constant blocks equal to the previous draw's are bound again
    // instead of uploaded; pass state equal to what the pass already has is not set again
    std::vector<uint8_t> up;
    uint64_t upStart, upLen;
    uint8_t lastVs[3520], lastPs[544];
    int64_t lastVsOff, lastPsOff;        // ring offsets of the last uploaded constant blocks in this submit (-1 none)
    uint8_t lastConst[256 + 256 + 16];   // (wb9) the last constant-attribute stream block of this submit
    int64_t lastConstOff;
    struct PassCache {
        WGPURenderPipeline pipe;
        WGPUBindGroup bg;
        uint32_t dyn[2];
        uint64_t vbOff[8], vbSize[8];
        float vp[4];
        uint32_t sc[4];
        float blend[4];
        uint32_t stencil;
        uint64_t ibOff, ibSize;
        int ibFmt;
    } pc;
};
Exec E;

// ---- (wb8) $B3_WEB_PROF=1: per-frame timing of the render thread, a log line every kProfWindow presents ----
// "prof rt": presents per second (avg, from the 99th-percentile interval, from the longest), the executor's CPU time per
// frame (every Tick's command execution between two presents), draws / writeBuffer calls and bytes / submits per frame,
// pipelines and bind groups created (and their ms), the GPU latency (submit of a present -> onSubmittedWorkDone), the
// animation frames lost to the in-flight limit or to an empty command ring (the game thread late), the rAF interval.
// "prof iv": the window's present intervals in 0.1 ms (tools/webprof.py turns them into fps percentiles).
// (wb9) also "prof dv": the *delivered* intervals, between the animation-frame time stamps of the ticks that presented
// (the vertical blank a picture is shown at; "prof iv" is the time the present's work finished, which moves with the
// executor's own time), divided by blanks as iv; "prof hitch" lines for a delivered interval over 25 ms per blank,
// with what that frame did (pipelines, textures, uploads, the in-flight limit); the present tick's own time (ptick:
// the animation-frame task that presents, the part of the work the next vertical blank waits for) and the time spent
// executing commands outside animation frames (early: $B3_WEBGPU_EARLY).
struct Prof {
    int on = -1;
    double lastPresent, lastTick, frameExec, tickStart;
    std::vector<float> iv, exec, dv, ptick;
    uint32_t draws, writes, submits, pipes, bgs, skipInflight, starved, ticks, ticksIdle, twoBlank;
    double writeBytes, pipeMs, bgMs, rafSum, rafMax, gpuLatSum, gpuLatMax, drawMs;
    uint32_t gpuLatN;
    double submitAt[64];
    // (wb9)
    double lastPresentRaf, tickRaf, earlyMs, asyncPipeMs;
    uint32_t earlyRuns, pipesAsync, pipesMissing, pipesWarm, warmLoaded, frameNo;
    struct Frame {   // what the frame being executed did (reset at its present): for the hitch lines
        uint32_t pipes, pipesAsync, missing, texCreated, uploads, skips;
        double pipeMs, uploadKB, texMs;
    } fr;
};
Prof P;
const uint32_t kProfWindow = 120;
bool ProfOn()
{
    if (P.on < 0) {
        const char *e = getenv("B3_WEB_PROF");
        P.on = e && *e && *e != '0';
    }
    return P.on > 0;
}
inline double Now() { return emscripten_get_now(); }

// ---- helpers ----
void Log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
void Log(const char *fmt, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    fprintf(stderr, "deburn3: webgpu: %s\n", buf);
}

uint64_t Fnv(const void *p, size_t n, uint64_t h = 0xcbf29ce484222325ull)
{
    const uint8_t *b = (const uint8_t *)p;
    for (size_t i = 0; i < n; i++)
        h = (h ^ b[i]) * 0x100000001b3ull;
    return h;
}

Tex *GetTex(uint32_t h) { return h && h < E.tex.size() ? E.tex[h] : NULL; }

// ---- (wb7) compatibility switches for browsers that render wrongly (Safari: "missing textures", 2026-12-02) ----
// Each one is a page parameter (?B3_WEBGPU_...=1); all are logged once in a "compat:" line when the device is ready.
//   B3_WEBGPU_RGBA=1       every BGRA8 texture / render target is RGBA8 (bytes swapped on upload and read-back)
//   B3_WEBGPU_NOMIPS=1     textures get one level; the game's smaller levels are not uploaded
//   B3_WEBGPU_SAMPLER=n    bit 1 nearest filtering, 2 no anisotropy, 4 clamp-to-edge addressing, 8 no mip clamp (LOD
//                          0..16 for every sampler)
//   B3_WEBGPU_NOBGRAVTX=1  no unorm8x4-bgra vertex attributes: D3DCOLOR vertex colours are converted to floats on the CPU
//   B3_WEBGPU_UPLOAD=1     texture uploads through a staging buffer + copyBufferToTexture instead of queue.writeTexture
int EnvInt(const char *name)
{
    const char *e = getenv(name);
    return e && *e ? atoi(e) : 0;
}
// (wb8) $B3_WEBGPU_BATCH: bit 1 one writeBuffer per upload batch, bit 2 constant blocks deduplicated, bit 4 redundant
// pass state skipped; (wb9) bit 8 shared vertex / index bindings: a draw with one vertex stream gets its data at an
// offset that is a multiple of its stride and draws from the ring bound once per pass (firstVertex / firstIndex /
// baseVertex) instead of binding its own range, and the constant-attribute stream reuses the last equal block, so a
// draw is usually just setBindGroup + draw; default 15 (all; wb8 was 7), 0 = the wb7 executor (a writeBuffer and every
// state call per draw)
int Batch()
{
    static int v = -1;
    if (v < 0) {
        const char *e = getenv("B3_WEBGPU_BATCH");
        v = e && *e ? atoi(e) : 15;
    }
    return v;
}
// every cached pass state unknown (all bytes 0xFF: no handle has that value, the floats are NaNs that compare unequal)
inline void ResetPassCache() { memset(&E.pc, 0xFF, sizeof E.pc); }
int Rgba() { static int v = EnvInt("B3_WEBGPU_RGBA"); return v; }
int NoMips() { static int v = EnvInt("B3_WEBGPU_NOMIPS"); return v; }
int SamplerMode() { static int v = EnvInt("B3_WEBGPU_SAMPLER"); return v; }
int NoBgraVtx() { static int v = EnvInt("B3_WEBGPU_NOBGRAVTX"); return v; }
int UploadMode() { static int v = EnvInt("B3_WEBGPU_UPLOAD"); return v; }
inline WGPUTextureFormat ColorFormat() { return Rgba() ? WGPUTextureFormat_RGBA8Unorm : WGPUTextureFormat_BGRA8Unorm; }

// Swaps bytes 0 and 2 of every 4-byte texel (BGRA <-> RGBA)
void SwapRB(uint8_t *p, size_t bytes)
{
    for (size_t i = 0; i + 3 < bytes; i += 4) {
        uint8_t t = p[i];
        p[i] = p[i + 2];
        p[i + 2] = t;
    }
}

// ---- textures ----
WGPUTextureFormat TexFormat(Format f, bool *decode)
{
    *decode = false;
    switch (f) {
    case FMT_BGRA8: return ColorFormat();
    case FMT_BC1: case FMT_BC2: case FMT_BC3:
        if (E.hasBC)
            return f == FMT_BC1 ? WGPUTextureFormat_BC1RGBAUnorm : f == FMT_BC2 ? WGPUTextureFormat_BC2RGBAUnorm
                                                                              : WGPUTextureFormat_BC3RGBAUnorm;
        *decode = true;
        return ColorFormat();
    case FMT_D16: return WGPUTextureFormat_Depth16Unorm;
    case FMT_D24S8: return WGPUTextureFormat_Depth24PlusStencil8;
    case FMT_D32F: return WGPUTextureFormat_Depth32Float;
    default: return WGPUTextureFormat_Undefined;
    }
}

Tex *MakeTex(const TextureDesc &base, const TextureDesc &d)
{
    if (!d.width || !d.height)
        return NULL;
    bool decode = false;
    WGPUTextureFormat fmt = TexFormat(d.format, &decode);
    if (fmt == WGPUTextureFormat_Undefined)
        return NULL;
    bool isBlock = d.format == FMT_BC1 || d.format == FMT_BC2 || d.format == FMT_BC3;
    if (isBlock && !decode && ((d.width & 3) || (d.height & 3))) {   // a BC texture must be whole blocks at level 0
        fmt = ColorFormat();
        decode = true;
    }
    Tex *t = new Tex();
    t->uid = ++E.nextUid;
    t->base = base;
    t->desc = d;
    if (!t->desc.levels || (NoMips() && !(d.flags & (TEX_RENDER_TARGET | TEX_DEPTH))))
        t->desc.levels = 1;
    {   // WebGPU: at most floor(log2(max(w, h))) + 1 levels (a larger count is a validation error, no texture)
        uint32_t mx = d.width > d.height ? d.width : d.height, maxLv = 1;
        while (mx > 1) { mx >>= 1; maxLv++; }
        if (t->desc.levels > maxLv) {
            static int warned;
            if (warned++ < 4)
                Log("a %ux%u texture with %u levels: %u kept", d.width, d.height, t->desc.levels, maxLv);
            t->desc.levels = maxLv;
        }
    }
    t->fmt = fmt;
    t->decode = decode;
    t->depth = (d.flags & TEX_DEPTH) != 0;
    t->cube = (d.flags & TEX_CUBE) != 0;
    t->stencil = d.format == FMT_D24S8;
    t->fresh = t->depth;
    WGPUTextureDescriptor td = WGPU_TEXTURE_DESCRIPTOR_INIT;
    td.usage = WGPUTextureUsage_CopySrc | WGPUTextureUsage_CopyDst | WGPUTextureUsage_TextureBinding;
    if (d.flags & (TEX_RENDER_TARGET | TEX_DEPTH))
        td.usage |= WGPUTextureUsage_RenderAttachment;
    td.dimension = WGPUTextureDimension_2D;
    td.size.width = d.width;
    td.size.height = t->cube ? d.width : d.height;
    td.size.depthOrArrayLayers = t->cube ? 6 : 1;
    td.format = fmt;
    td.mipLevelCount = t->desc.levels;
    td.sampleCount = 1;
    t->tex = wgpuDeviceCreateTexture(E.device, &td);
    if (!t->tex) {
        delete t;
        return NULL;
    }
    WGPUTextureViewDescriptor vd = WGPU_TEXTURE_VIEW_DESCRIPTOR_INIT;
    vd.format = fmt;
    vd.dimension = t->cube ? WGPUTextureViewDimension_Cube : WGPUTextureViewDimension_2D;
    vd.baseMipLevel = 0;
    vd.mipLevelCount = t->desc.levels;
    vd.baseArrayLayer = 0;
    vd.arrayLayerCount = t->cube ? 6 : 1;
    vd.aspect = WGPUTextureAspect_All;
    if (!t->depth)   // a depth buffer is never sampled (DrawImpl binds the white texture instead)
        t->sampled = wgpuTextureCreateView(t->tex, &vd);
    if (d.flags & (TEX_RENDER_TARGET | TEX_DEPTH)) {
        WGPUTextureViewDescriptor ad = WGPU_TEXTURE_VIEW_DESCRIPTOR_INIT;
        ad.format = fmt;
        ad.dimension = WGPUTextureViewDimension_2D;
        ad.baseMipLevel = 0;
        ad.mipLevelCount = 1;
        ad.baseArrayLayer = 0;
        ad.arrayLayerCount = 1;
        ad.aspect = WGPUTextureAspect_All;
        t->attach = wgpuTextureCreateView(t->tex, &ad);
    }
    return t;
}

// $B3_WEBGPU_TESTFREE (diagnostic, wb7): 1 = textures are released without wgpuTextureDestroy, 2 = textures and their
// views are never released (leaked), 4 = read-back buffers are never released, 8 = read-back buffers destroyed
int TestFree()
{
    static int v = -1;
    if (v < 0) {
        const char *e = getenv("B3_WEBGPU_TESTFREE");
        v = e && *e ? atoi(e) : 0;
        if (v)
            Log("diagnostic: B3_WEBGPU_TESTFREE=%d", v);
    }
    return v;
}

void ReleaseTexObjects(Tex *t)
{
    if (TestFree() & 2) {
        t->sampled = t->attach = NULL;
        t->tex = NULL;
        return;
    }
    if (TestFree() & 1) {
        if (t->sampled) wgpuTextureViewRelease(t->sampled);
        if (t->attach) wgpuTextureViewRelease(t->attach);
        if (t->tex) wgpuTextureRelease(t->tex);
        t->sampled = t->attach = NULL;
        t->tex = NULL;
        return;
    }
    if (t->sampled) wgpuTextureViewRelease(t->sampled);
    if (t->attach) wgpuTextureViewRelease(t->attach);
    if (t->tex) {
        wgpuTextureDestroy(t->tex);
        wgpuTextureRelease(t->tex);
    }
    t->sampled = t->attach = NULL;
    t->tex = NULL;
}

// Textures the current encoder may still reference are destroyed after its submit (FlushDead)
void Retire(Tex *t) { E.dead.push_back(t); }

Tex *MakeInternal(uint32_t w, uint32_t h, Format f, uint32_t flags)
{
    TextureDesc d = {w, h, 1, f, flags | TEX_NOSCALE};
    return MakeTex(d, d);
}

// ---- encoder / pass ----
void EnsureEncoder()
{
    if (E.enc)
        return;
    E.enc = wgpuDeviceCreateCommandEncoder(E.device, NULL);
    E.encGen++;
}

// $B3_WEBGPU_PASSFIX (diagnostic, Firefox on macOS 2026-12-02: whole-target colour clears + draws stop the canvas
// updating): 1 = a colour clear gets a pass of its own, 2 = no occlusion query set on passes (queries answer
// "visible"), 4 = whole-target clears drawn instead of load-op clears
int PassFix()
{
    static int v = -1;
    if (v < 0) {
        const char *e = getenv("B3_WEBGPU_PASSFIX");
        v = e && *e ? atoi(e) : 0;
        if (v)
            Log("diagnostic: B3_WEBGPU_PASSFIX=%d", v);
    }
    return v;
}

void EndPass()
{
    if (!E.pass)
        return;
    if (E.openSlot >= 0 && E.openBegun && !E.openEnded) {
        wgpuRenderPassEncoderEndOcclusionQuery(E.pass);   // a query cannot span passes
        E.openEnded = true;
    }
    wgpuRenderPassEncoderEnd(E.pass);
    wgpuRenderPassEncoderRelease(E.pass);
    E.pass = NULL;
}

void FlushDead()
{
    for (Tex *t : E.dead) {
        ReleaseTexObjects(t);
        delete t;
    }
    E.dead.clear();
    if (E.bindGroups.size() > 6000) {
        for (auto &kv : E.bindGroups)
            wgpuBindGroupRelease(kv.second);
        E.bindGroups.clear();
    }
}

void OnQueryMapped(WGPUMapAsyncStatus status, WGPUStringView message, void *u1, void *)
{
    (void)message;
    QueryJob *job = (QueryJob *)u1;
    const uint64_t *r = status == WGPUMapAsyncStatus_Success
                            ? (const uint64_t *)wgpuBufferGetConstMappedRange(job->buffer, 0, job->count * 8)
                            : NULL;
    for (uint32_t i = 0; i < job->count; i++) {
        uint32_t slot = job->slots[i];
        E.sh->queryResult[slot].store(r ? r[i] : 0, std::memory_order_relaxed);
        E.sh->queryReady[slot].store(1, std::memory_order_release);
    }
    if (r)
        wgpuBufferUnmap(job->buffer);
    job->busy = false;
}

// (wb8) the gathered ring bytes to the GPU buffer (queue order: before the encoder that reads them is submitted)
void FlushUpload()
{
    if (!E.upLen)
        return;
    uint32_t n = AlignUp((uint32_t)E.upLen, 4);
    wgpuQueueWriteBuffer(E.queue, E.ring, E.upStart, E.up.data(), n);
    if (P.on > 0) {
        P.writes++;
        P.writeBytes += n;
    }
    E.upStart += E.upLen;
    E.upLen = 0;
}

// Finishes the encoder and submits it (with the occlusion queries it began resolved and read back)
void Submit()
{
    EndPass();
    FlushUpload();
    E.upStart = 0;
    E.lastVsOff = E.lastPsOff = -1;
    E.lastConstOff = -1;
    if (!E.enc)
        return;
    QueryJob *job = NULL;
    if (E.qCount) {
        for (QueryJob &j : E.jobs)
            if (!j.busy) {
                job = &j;
                break;
            }
        if (job) {
            wgpuCommandEncoderResolveQuerySet(E.enc, E.queries, 0, E.qCount, E.queryResolve, 0);
            wgpuCommandEncoderCopyBufferToBuffer(E.enc, E.queryResolve, 0, job->buffer, 0, E.qCount * 8ull);
            job->count = E.qCount;
            memcpy(job->slots, E.qSlot, E.qCount * sizeof(uint32_t));
        } else {   // every read-back buffer is still in flight: those tests read as 0
            for (uint32_t i = 0; i < E.qCount; i++) {
                E.sh->queryResult[E.qSlot[i]].store(0, std::memory_order_relaxed);
                E.sh->queryReady[E.qSlot[i]].store(1, std::memory_order_release);
            }
        }
    }
    WGPUCommandBuffer cb = wgpuCommandEncoderFinish(E.enc, NULL);
    wgpuCommandEncoderRelease(E.enc);
    E.enc = NULL;
    wgpuQueueSubmit(E.queue, 1, &cb);
    wgpuCommandBufferRelease(cb);
    if (P.on > 0)
        P.submits++;
    if (job) {
        job->busy = true;
        WGPUBufferMapCallbackInfo ci = WGPU_BUFFER_MAP_CALLBACK_INFO_INIT;
        ci.mode = WGPUCallbackMode_AllowSpontaneous;
        ci.callback = OnQueryMapped;
        ci.userdata1 = job;
        wgpuBufferMapAsync(job->buffer, WGPUMapMode_Read, 0, job->count * 8ull, ci);
    }
    E.qCount = 0;
    E.ringOff = 0;
    FlushDead();
}

void TargetSize(uint32_t *w, uint32_t *h)
{
    Tex *c = E.cur[0], *d = E.cur[1];
    *w = c ? c->desc.width : d ? d->desc.width : 0;
    *h = c ? c->desc.height : d ? d->desc.height : 0;
    if (c && d) {
        if (d->desc.width < *w) *w = d->desc.width;
        if (d->desc.height < *h) *h = d->desc.height;
    }
}

Tex *ScratchDepth(const Tex *like, uint32_t w, uint32_t h)
{
    uint64_t key = ((uint64_t)w << 40) ^ ((uint64_t)h << 16) ^ (uint64_t)like->desc.format;
    auto it = E.scratch.find(key);
    if (it != E.scratch.end())
        return it->second;
    TextureDesc d = {w, h, 1, like->desc.format, TEX_DEPTH | TEX_NOSCALE};
    Tex *t = MakeTex(d, d);
    E.scratch[key] = t;
    return t;
}

// Begins a render pass on the requested targets if that is not what is open; applies the pending clear as load ops.
bool EnsurePass()
{
    Tex *c = E.cur[0], *d = E.cur[1];
    if (!c && !d)
        return false;
    if (E.pass && E.passColor == c && E.passReqDepth == d)
        return true;
    EndPass();
    EnsureEncoder();
    Tex *dUse = d;
    if (c && d && (c->desc.width != d->desc.width || c->desc.height != d->desc.height)) {
        static bool warned = false;
        if (!warned) {
            Log("a %ux%u depth buffer with a %ux%u target: using a scratch depth buffer (contents are not kept)",
                d->desc.width, d->desc.height, c->desc.width, c->desc.height);
            warned = true;
        }
        dUse = ScratchDepth(d, c->desc.width, c->desc.height);
    }
    WGPURenderPassColorAttachment ca = WGPU_RENDER_PASS_COLOR_ATTACHMENT_INIT;
    WGPURenderPassDepthStencilAttachment da = WGPU_RENDER_PASS_DEPTH_STENCIL_ATTACHMENT_INIT;
    WGPURenderPassDescriptor rp = WGPU_RENDER_PASS_DESCRIPTOR_INIT;
    if (c) {
        ca.view = c->attach;
        bool clear = E.pendAny && E.pend.color;
        ca.loadOp = clear ? WGPULoadOp_Clear : WGPULoadOp_Load;
        ca.storeOp = WGPUStoreOp_Store;
        if (clear) {
            ca.clearValue.r = E.pend.rgba[0];
            ca.clearValue.g = E.pend.rgba[1];
            ca.clearValue.b = E.pend.rgba[2];
            ca.clearValue.a = E.pend.rgba[3];
        }
        rp.colorAttachmentCount = 1;
        rp.colorAttachments = &ca;
    }
    if (dUse) {
        da.view = dUse->attach;
        bool freshClear = dUse->fresh;   // a new depth buffer starts at 1 / 0 (WebGPU textures start at 0)
        bool clearD = (E.pendAny && E.pend.depth) || freshClear;
        da.depthLoadOp = clearD ? WGPULoadOp_Clear : WGPULoadOp_Load;
        da.depthStoreOp = WGPUStoreOp_Store;
        da.depthClearValue = E.pendAny && E.pend.depth ? E.pend.depthValue : 1.0f;
        if (dUse->stencil) {
            bool clearS = (E.pendAny && E.pend.stencil) || freshClear;
            da.stencilLoadOp = clearS ? WGPULoadOp_Clear : WGPULoadOp_Load;
            da.stencilStoreOp = WGPUStoreOp_Store;
            da.stencilClearValue = E.pendAny && E.pend.stencil ? E.pend.stencilValue : 0;
        } else {
            da.stencilLoadOp = WGPULoadOp_Undefined;
            da.stencilStoreOp = WGPUStoreOp_Undefined;
        }
        dUse->fresh = false;
        rp.depthStencilAttachment = &da;
    }
    rp.occlusionQuerySet = (PassFix() & 2) ? NULL : E.queries;
    E.pass = wgpuCommandEncoderBeginRenderPass(E.enc, &rp);
    if ((PassFix() & 1) && c && ca.loadOp == WGPULoadOp_Clear) {
        // $B3_WEBGPU_PASSFIX bit 1: the colour clear gets a pass of its own; the draws go into a second pass that loads
        wgpuRenderPassEncoderEnd(E.pass);
        wgpuRenderPassEncoderRelease(E.pass);
        ca.loadOp = WGPULoadOp_Load;
        if (dUse) {
            da.depthLoadOp = WGPULoadOp_Load;
            if (dUse->stencil)
                da.stencilLoadOp = WGPULoadOp_Load;
        }
        E.pass = wgpuCommandEncoderBeginRenderPass(E.enc, &rp);
    }
    E.passColor = c;
    E.passDepth = dUse;
    E.passReqDepth = d;
    E.pendAny = false;
    ResetPassCache();
    if (c) c->usedGen = E.encGen;
    if (dUse) dUse->usedGen = E.encGen;
    return E.pass != NULL;
}

// An unapplied clear of the current targets is applied by an empty pass before they change
void FlushPending()
{
    if (!E.pendAny)
        return;
    EnsurePass();
    EndPass();
    E.pendAny = false;
}

void SetCur(Tex *color, Tex *depth)
{
    if (E.cur[0] == color && E.cur[1] == depth)
        return;
    FlushPending();
    EndPass();   // so a clear of the new targets before their first draw can become a load op
    E.cur[0] = color;
    E.cur[1] = depth;
}

// ---- samplers, layouts, bind groups ----
Sampler *GetSampler(const SamplerState &ss)
{
    uint64_t h = Fnv(&ss, sizeof ss);
    auto it = E.samplers.find(h);
    if (it != E.samplers.end())
        return &it->second;
    static const WGPUAddressMode kAddr[] = {WGPUAddressMode_Repeat, WGPUAddressMode_MirrorRepeat,
                                            WGPUAddressMode_ClampToEdge, WGPUAddressMode_ClampToEdge};   // no border colour
    WGPUSamplerDescriptor sd = WGPU_SAMPLER_DESCRIPTOR_INIT;
    sd.addressModeU = kAddr[ss.u & 3];
    sd.addressModeV = kAddr[ss.v & 3];
    sd.addressModeW = kAddr[ss.w & 3];
    sd.magFilter = ss.magFilter == FILTER_LINEAR ? WGPUFilterMode_Linear : WGPUFilterMode_Nearest;
    sd.minFilter = ss.minFilter == FILTER_LINEAR ? WGPUFilterMode_Linear : WGPUFilterMode_Nearest;
    sd.mipmapFilter = ss.mipFilter == FILTER_LINEAR ? WGPUMipmapFilterMode_Linear : WGPUMipmapFilterMode_Nearest;
    sd.lodMinClamp = 0.0f;
    sd.lodMaxClamp = ss.mipEnable ? 16.0f : 0.25f;
    sd.compare = WGPUCompareFunction_Undefined;
    bool allLinear = ss.magFilter == FILTER_LINEAR && ss.minFilter == FILTER_LINEAR && ss.mipFilter == FILTER_LINEAR;
    sd.maxAnisotropy = allLinear && ss.maxAnisotropy > 1 ? (ss.maxAnisotropy > 16 ? 16 : ss.maxAnisotropy) : 1;
    if (int m = SamplerMode()) {   // B3_WEBGPU_SAMPLER (compatibility bisect)
        if (m & 1) {
            sd.magFilter = sd.minFilter = WGPUFilterMode_Nearest;
            sd.mipmapFilter = WGPUMipmapFilterMode_Nearest;
            sd.maxAnisotropy = 1;
        }
        if (m & 2)
            sd.maxAnisotropy = 1;
        if (m & 4)
            sd.addressModeU = sd.addressModeV = sd.addressModeW = WGPUAddressMode_ClampToEdge;
        if (m & 8)
            sd.lodMaxClamp = 16.0f;
    }
    Sampler s;
    s.s = wgpuDeviceCreateSampler(E.device, &sd);
    s.uid = ++E.nextUid;
    return &(E.samplers[h] = s);
}

void CreateLayouts()
{
    for (uint32_t mask = 0; mask < 16; mask++) {
        WGPUBindGroupLayoutEntry e[10];
        for (uint32_t i = 0; i < 10; i++) {
            e[i] = WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT;
            e[i].binding = i;
            if (i < 2) {
                e[i].visibility = i == 0 ? WGPUShaderStage_Vertex : WGPUShaderStage_Fragment;
                e[i].buffer.type = WGPUBufferBindingType_Uniform;
                e[i].buffer.hasDynamicOffset = 1;
                e[i].buffer.minBindingSize = i == 0 ? kVsBytes : kPsBytes;
            } else if (i < 6) {
                e[i].visibility = WGPUShaderStage_Fragment;
                e[i].texture.sampleType = WGPUTextureSampleType_Float;
                e[i].texture.viewDimension =
                    (mask >> (i - 2)) & 1 ? WGPUTextureViewDimension_Cube : WGPUTextureViewDimension_2D;
            } else {
                e[i].visibility = WGPUShaderStage_Fragment;
                e[i].sampler.type = WGPUSamplerBindingType_Filtering;
            }
        }
        WGPUBindGroupLayoutDescriptor bd = WGPU_BIND_GROUP_LAYOUT_DESCRIPTOR_INIT;
        bd.entryCount = 10;
        bd.entries = e;
        E.bgl[mask] = wgpuDeviceCreateBindGroupLayout(E.device, &bd);
        WGPUPipelineLayoutDescriptor pd = WGPU_PIPELINE_LAYOUT_DESCRIPTOR_INIT;
        pd.bindGroupLayoutCount = 1;
        pd.bindGroupLayouts = &E.bgl[mask];
        E.layout[mask] = wgpuDeviceCreatePipelineLayout(E.device, &pd);
    }
}

WGPUBindGroup GetBindGroup(uint32_t mask, Tex *const tex[kMaxTextures], Sampler *const smp[kMaxTextures])
{
    char key[1 + 8 * 8];
    key[0] = (char)mask;
    for (int i = 0; i < 4; i++) {
        memcpy(key + 1 + i * 8, &tex[i]->uid, 8);
        memcpy(key + 33 + i * 8, &smp[i]->uid, 8);
    }
    std::string k(key, sizeof key);
    auto it = E.bindGroups.find(k);
    if (it != E.bindGroups.end())
        return it->second;
    double t0 = P.on > 0 ? Now() : 0;
    WGPUBindGroupEntry be[10];
    for (uint32_t i = 0; i < 10; i++) {
        be[i] = WGPU_BIND_GROUP_ENTRY_INIT;
        be[i].binding = i;
        if (i < 2) {
            be[i].buffer = E.ring;
            be[i].offset = 0;
            be[i].size = i == 0 ? kVsBytes : kPsBytes;
        } else if (i < 6) {
            be[i].textureView = tex[i - 2]->sampled;
        } else {
            be[i].sampler = smp[i - 6]->s;
        }
    }
    WGPUBindGroupDescriptor gd = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
    gd.layout = E.bgl[mask];
    gd.entryCount = 10;
    gd.entries = be;
    WGPUBindGroup bg = wgpuDeviceCreateBindGroup(E.device, &gd);
    E.bindGroups[k] = bg;
    if (P.on > 0) {
        P.bgs++;
        P.bgMs += Now() - t0;
    }
    return bg;
}

// ---- shaders ----
uint64_t ShaderHash(uint32_t stage, const char *wgsl)
{
    uint64_t h = 1469598103934665603ull ^ stage;
    for (const char *p = wgsl; *p; p++) {
        h ^= (uint8_t)*p;
        h *= 1099511628211ull;
    }
    return h;
}
std::unordered_map<uint64_t, ShaderRec *> g_shaderByHash;   // (wb9) one record per text (prewarmed ones included)

ShaderRec *MakeShader(uint32_t stage, const char *wgsl)
{
    uint64_t hash = ShaderHash(stage, wgsl);
    auto found = g_shaderByHash.find(hash);
    if (found != g_shaderByHash.end())
        return found->second;
    WGPUShaderSourceWGSL src = WGPU_SHADER_SOURCE_WGSL_INIT;
    src.code.data = wgsl;
    src.code.length = strlen(wgsl);
    WGPUShaderModuleDescriptor d = WGPU_SHADER_MODULE_DESCRIPTOR_INIT;
    d.nextInChain = &src.chain;
    ShaderRec *r = new ShaderRec();
    r->module = wgpuDeviceCreateShaderModule(E.device, &d);
    static int dumped = 0;   // $B3_WEBGPU_TRACE=2: the text of the first 12 game shaders
    if (const char *t = getenv("B3_WEBGPU_TRACE"))
        if (*t == '2' && dumped++ < 26 && dumped > 11)
            fprintf(stderr, "deburn3: webgpu: shader %s #%d:\n%s\n---- end shader\n", stage == STAGE_VERTEX ? "vertex" : "pixel",
                    dumped, wgsl);
    r->stage = stage;
    r->cubeMask = 0;
    r->uintMask = 0;
    if (stage == STAGE_VERTEX)
        for (int i = 0; i < 16; i++) {
            char pat[40];
            snprintf(pat, sizeof pat, "@location(%d) v%d: u32", i, i);
            if (strstr(wgsl, pat))
                r->uintMask |= 1u << i;
        }
    if (stage == STAGE_PIXEL)
        for (int i = 0; i < 4; i++) {
            char pat[40];
            snprintf(pat, sizeof pat, "var tex%d: texture_cube", i);
            if (strstr(wgsl, pat))
                r->cubeMask |= 1u << i;
        }
    r->hash = hash;
    r->text = wgsl;
    r->game = false;
    g_shaderByHash[hash] = r;
    return r;
}

// ---- vertex layout ----
uint32_t AttrBytes(VertexFormat f)
{
    switch (f) {
    case VF_FLOAT1: case VF_UINT1: case VF_BGRA8_UNORM: return 4;   // (VF_BGRA8 is one dword)
    case VF_FLOAT2: return 8;
    case VF_FLOAT3: return 12;
    case VF_FLOAT4: return 16;
    case VF_SHORT1: case VF_SHORT1_NORM: return 2;
    case VF_SHORT2: case VF_SHORT2_NORM: return 4;
    case VF_SHORT3: case VF_SHORT3_NORM: return 6;
    case VF_SHORT4: case VF_SHORT4_NORM: return 8;
    case VF_UBYTE1_NORM: return 1;
    case VF_UBYTE2_NORM: return 2;
    case VF_UBYTE3_NORM: return 3;
    case VF_UBYTE4_NORM: return 4;
    default: return 0;
    }
}

uint32_t AttrComponents(VertexFormat f)
{
    switch (f) {
    case VF_FLOAT1: case VF_SHORT1: case VF_SHORT1_NORM: case VF_UBYTE1_NORM: case VF_UINT1: return 1;
    case VF_FLOAT2: case VF_SHORT2: case VF_SHORT2_NORM: case VF_UBYTE2_NORM: return 2;
    case VF_FLOAT3: case VF_SHORT3: case VF_SHORT3_NORM: case VF_UBYTE3_NORM: return 3;
    default: return 4;
    }
}

const WGPUVertexFormat kNoFormat = (WGPUVertexFormat)0;   // the enum has no Undefined member

// The native vertex format that reads the game's attribute as is, and the bytes that fetch reads; UNDEFINED if none
WGPUVertexFormat NativeFormat(VertexFormat f, uint32_t *readBytes)
{
    switch (f) {
    case VF_FLOAT1: *readBytes = 4; return WGPUVertexFormat_Float32;
    case VF_FLOAT2: *readBytes = 8; return WGPUVertexFormat_Float32x2;
    case VF_FLOAT3: *readBytes = 12; return WGPUVertexFormat_Float32x3;
    case VF_FLOAT4: *readBytes = 16; return WGPUVertexFormat_Float32x4;
    case VF_BGRA8_UNORM:   // B3_WEBGPU_NOBGRAVTX: converted to floats instead (browsers without unorm8x4-bgra)
        *readBytes = 4;
        return NoBgraVtx() ? kNoFormat : WGPUVertexFormat_Unorm8x4BGRA;
    case VF_SHORT1_NORM: case VF_SHORT2_NORM: *readBytes = 4; return WGPUVertexFormat_Snorm16x2;
    case VF_SHORT3_NORM: case VF_SHORT4_NORM: *readBytes = 8; return WGPUVertexFormat_Snorm16x4;
    case VF_UBYTE1_NORM: *readBytes = 1; return WGPUVertexFormat_Unorm8;
    case VF_UBYTE2_NORM: *readBytes = 2; return WGPUVertexFormat_Unorm8x2;
    case VF_UBYTE3_NORM: case VF_UBYTE4_NORM: *readBytes = 4; return WGPUVertexFormat_Unorm8x4;
    case VF_UINT1: *readBytes = 4; return WGPUVertexFormat_Uint32;
    default: *readBytes = 0; return kNoFormat;   // VF_SHORT1..4 (sscaled): no WebGPU format
    }
}

WGPUVertexFormat FloatFormat(uint32_t n)
{
    return n == 1 ? WGPUVertexFormat_Float32 : n == 2 ? WGPUVertexFormat_Float32x2
                                           : n == 3 ? WGPUVertexFormat_Float32x3 : WGPUVertexFormat_Float32x4;
}

// One attribute as floats (the components the format has)
void DecodeAttr(VertexFormat f, const uint8_t *p, float *out)
{
    uint32_t n = AttrComponents(f);
    switch (f) {
    case VF_FLOAT1: case VF_FLOAT2: case VF_FLOAT3: case VF_FLOAT4:
        memcpy(out, p, n * 4);
        break;
    case VF_BGRA8_UNORM:
        out[0] = p[2] / 255.0f; out[1] = p[1] / 255.0f; out[2] = p[0] / 255.0f; out[3] = p[3] / 255.0f;
        break;
    case VF_SHORT1: case VF_SHORT2: case VF_SHORT3: case VF_SHORT4:
        for (uint32_t i = 0; i < n; i++) { int16_t v; memcpy(&v, p + 2 * i, 2); out[i] = (float)v; }
        break;
    case VF_SHORT1_NORM: case VF_SHORT2_NORM: case VF_SHORT3_NORM: case VF_SHORT4_NORM:
        for (uint32_t i = 0; i < n; i++) {
            int16_t v;
            memcpy(&v, p + 2 * i, 2);
            float x = (float)v / 32767.0f;
            out[i] = x < -1.0f ? -1.0f : x;
        }
        break;
    case VF_UBYTE1_NORM: case VF_UBYTE2_NORM: case VF_UBYTE3_NORM: case VF_UBYTE4_NORM:
        for (uint32_t i = 0; i < n; i++)
            out[i] = p[i] / 255.0f;
        break;
    default:
        for (uint32_t i = 0; i < n; i++) out[i] = 0.0f;
        break;
    }
}

// The slots and attribute formats of a pipeline state (the same function builds the pipeline and the vertex data)
// A register the vertex shader reads as u32 (NORMPACKED3: VF_UINT1) must be fed a uint32 attribute and any other as a
// vec4f: an attribute of the other kind (or none) reads the constant stream instead, as the Vulkan backend's missing
// registers do
inline bool IsConstAttr(const VertexAttribute &a, uint32_t i, uint32_t uintMask)
{
    return a.format == VF_NONE || a.stream >= kMaxStreams - 1 || (((uintMask >> i) & 1) != 0) != (a.format == VF_UINT1);
}

void BuildLayout(const PipelineState &ps, uint32_t uintMask, VLayout &vl)
{
    memset(&vl, 0, sizeof vl);
    int slotOf[kMaxStreams];
    for (int i = 0; i < kMaxStreams; i++)
        slotOf[i] = -1;
    bool wantConst = false;
    bool streamUsed[kMaxStreams] = {};
    for (uint32_t i = 0; i < kMaxAttributes; i++) {
        const VertexAttribute &a = ps.attributes[i];
        if (IsConstAttr(a, i, uintMask))
            wantConst = true;
        else
            streamUsed[a.stream] = true;
    }
    uint32_t nreal = 0;
    for (uint32_t s = 0; s < kMaxStreams - 1; s++)
        if (streamUsed[s]) {
            if (nreal + (wantConst ? 1u : 0u) >= kMaxSlots) {   // more streams than WebGPU has vertex buffers
                static bool warned = false;
                if (!warned) {
                    Log("more than %u vertex streams in one draw: the extra streams read as constants", kMaxSlots - 1);
                    warned = true;
                }
                wantConst = true;
                streamUsed[s] = false;
                continue;
            }
            slotOf[s] = (int)nreal;
            vl.buf[nreal].stream = (int)s;
            vl.buf[nreal].srcStride = ps.streamStride[s];
            vl.buf[nreal].stride = ps.streamStride[s];
            nreal++;
        }
    vl.nbuf = nreal;
    uint32_t constSlot = 0;
    if (wantConst) {
        constSlot = nreal;
        vl.buf[constSlot].stream = -1;
        vl.nbuf = nreal + 1;
    }
    for (uint32_t i = 0; i < kMaxAttributes; i++) {
        const VertexAttribute &a = ps.attributes[i];
        VLayout::Att &o = vl.att[i];
        if (IsConstAttr(a, i, uintMask) || slotOf[a.stream] < 0) {
            // a constant: the 16-byte register i of the constant stream (or what the attribute names on stream 15)
            o.slot = constSlot;
            bool wantU = (uintMask >> i) & 1;
            if (a.format != VF_NONE && a.stream == kMaxStreams - 1 && (a.format == VF_UINT1) == wantU) {
                uint32_t rb;
                WGPUVertexFormat nf = NativeFormat(a.format, &rb);
                if (nf != kNoFormat && a.offset % 4 == 0 && a.offset + rb <= 256) {
                    o.format = nf;
                    o.offset = a.offset;
                    continue;
                }
                if (a.format == VF_BGRA8_UNORM && a.offset + 4 <= 256) {   // NOBGRAVTX: floats after the 256 bytes
                    o.format = WGPUVertexFormat_Float32x4;
                    o.offset = 256 + i * 16;
                    o.src = a.format;
                    o.srcOffset = a.offset;
                    o.conv = true;
                    continue;
                }
            }
            o.format = wantU ? WGPUVertexFormat_Uint32 : WGPUVertexFormat_Float32x4;
            o.offset = i * 16;
            continue;
        }
        o.slot = (uint32_t)slotOf[a.stream];
        o.src = a.format;
        o.srcOffset = a.offset;
        VLayout::Buf &b = vl.buf[o.slot];
        uint32_t rb = 0;
        WGPUVertexFormat nf = NativeFormat(a.format, &rb);
        uint32_t align = rb < 4 ? rb : 4;
        bool native = nf != kNoFormat &&(!align || a.offset % align == 0) &&
                      (b.srcStride == 0 || a.offset + rb <= b.srcStride);
        if (native) {
            o.format = nf;
            o.offset = a.offset;
        } else {
            o.conv = true;
            b.repack = true;
        }
    }
    // converted attributes are appended after the game's vertex, floats (4 bytes each); strides are multiples of 4
    for (uint32_t s = 0; s < vl.nbuf; s++) {
        VLayout::Buf &b = vl.buf[s];
        if (b.stream < 0)
            continue;
        if (b.srcStride % 4 != 0 && b.srcStride)
            b.repack = true;   // arrayStride must be a multiple of 4: repack with the vertex rounded up
        if (!b.repack)
            continue;
        if (!b.srcStride)   // a constant stream is repacked as converted floats only: nothing stays native
            for (uint32_t i = 0; i < kMaxAttributes; i++)
                if (vl.att[i].slot == s && vl.att[i].src != VF_NONE)
                    vl.att[i].conv = true;
        uint32_t base = b.srcStride ? AlignUp(b.srcStride, 4) : 0;
        uint32_t off = base;
        for (uint32_t i = 0; i < kMaxAttributes; i++) {
            VLayout::Att &o = vl.att[i];
            if (o.slot != s || !o.conv)
                continue;
            uint32_t n = AttrComponents(o.src);
            o.format = FloatFormat(n);
            o.offset = off;
            off += 4 * n;
        }
        b.extra = off - b.srcStride;
        b.stride = b.srcStride ? off : 0;   // a constant (stride 0) stream stays one vertex long
    }
}

// ---- pipelines ----
const WGPUCompareFunction kCmp[8] = {WGPUCompareFunction_Never, WGPUCompareFunction_Less, WGPUCompareFunction_Equal,
                                     WGPUCompareFunction_LessEqual, WGPUCompareFunction_Greater,
                                     WGPUCompareFunction_NotEqual, WGPUCompareFunction_GreaterEqual,
                                     WGPUCompareFunction_Always};
const WGPUStencilOperation kSop[8] = {WGPUStencilOperation_Keep, WGPUStencilOperation_Zero, WGPUStencilOperation_Replace,
                                      WGPUStencilOperation_IncrementClamp, WGPUStencilOperation_DecrementClamp,
                                      WGPUStencilOperation_Invert, WGPUStencilOperation_IncrementWrap,
                                      WGPUStencilOperation_DecrementWrap};
const WGPUBlendOperation kBop[5] = {WGPUBlendOperation_Add, WGPUBlendOperation_Subtract,
                                    WGPUBlendOperation_ReverseSubtract, WGPUBlendOperation_Min, WGPUBlendOperation_Max};
// colour channels; CONST_ALPHA uses the constant too (the draw sets it to (a, a, a, a))
const WGPUBlendFactor kBlend[15] = {
    WGPUBlendFactor_Zero, WGPUBlendFactor_One, WGPUBlendFactor_Src, WGPUBlendFactor_OneMinusSrc,
    WGPUBlendFactor_SrcAlpha, WGPUBlendFactor_OneMinusSrcAlpha, WGPUBlendFactor_DstAlpha,
    WGPUBlendFactor_OneMinusDstAlpha, WGPUBlendFactor_Dst, WGPUBlendFactor_OneMinusDst,
    WGPUBlendFactor_SrcAlphaSaturated, WGPUBlendFactor_Constant, WGPUBlendFactor_OneMinusConstant,
    WGPUBlendFactor_Constant, WGPUBlendFactor_OneMinusConstant};
// the alpha channel: colour factors on alpha are the alpha factors
const WGPUBlendFactor kBlendAlpha[15] = {
    WGPUBlendFactor_Zero, WGPUBlendFactor_One, WGPUBlendFactor_SrcAlpha, WGPUBlendFactor_OneMinusSrcAlpha,
    WGPUBlendFactor_SrcAlpha, WGPUBlendFactor_OneMinusSrcAlpha, WGPUBlendFactor_DstAlpha,
    WGPUBlendFactor_OneMinusDstAlpha, WGPUBlendFactor_DstAlpha, WGPUBlendFactor_OneMinusDstAlpha,
    WGPUBlendFactor_One, WGPUBlendFactor_Constant, WGPUBlendFactor_OneMinusConstant, WGPUBlendFactor_Constant,
    WGPUBlendFactor_OneMinusConstant};
const WGPUPrimitiveTopology kTopo[6] = {WGPUPrimitiveTopology_PointList, WGPUPrimitiveTopology_LineList,
                                        WGPUPrimitiveTopology_LineStrip, WGPUPrimitiveTopology_TriangleList,
                                        WGPUPrimitiveTopology_TriangleStrip, WGPUPrimitiveTopology_TriangleList};

// A pipeline descriptor with the arrays it points to. (wb9) Filled from the key's parts only (the formats, not the
// textures), so the pipeline list (below) can create the same pipeline before the game first draws with it.
struct PipeDesc {
    WGPUVertexAttribute attrs[kMaxAttributes];
    WGPUVertexBufferLayout bufs[kMaxSlots];
    WGPURenderPipelineDescriptor pd;
    WGPUDepthStencilState dss;
    WGPUBlendState bs;
    WGPUColorTargetState ct;
    WGPUFragmentState fsd;
};

// stripByte: 0, or 1 + the index format of an indexed strip (the key's last byte)
void FillPipeDesc(PipeDesc &b, const PipelineState &ps, ShaderRec *vs, ShaderRec *fs, const VLayout &vl,
                  WGPUTextureFormat cf, WGPUTextureFormat df, uint8_t stripByte)
{
    WGPUVertexAttribute *attrs = b.attrs;
    WGPUVertexBufferLayout *bufs = b.bufs;
    bool c = cf != WGPUTextureFormat_Undefined, d = df != WGPUTextureFormat_Undefined;
    bool dStencil = df == WGPUTextureFormat_Depth24PlusStencil8;   // Tex::stencil (FMT_D24S8)
    bool stripIndexed = stripByte != 0;
    WGPUIndexFormat idxFormat = stripByte ? (WGPUIndexFormat)(stripByte - 1) : WGPUIndexFormat_Undefined;
    uint32_t na = 0;
    for (uint32_t s = 0; s < vl.nbuf; s++) {
        bufs[s] = WGPU_VERTEX_BUFFER_LAYOUT_INIT;
        bufs[s].stepMode = WGPUVertexStepMode_Vertex;
        bufs[s].arrayStride = vl.buf[s].stream < 0 ? 0 : vl.buf[s].stride;
        bufs[s].attributes = attrs + na;
        uint32_t n = 0;
        for (uint32_t i = 0; i < kMaxAttributes; i++)
            if (vl.att[i].slot == s) {
                attrs[na] = WGPU_VERTEX_ATTRIBUTE_INIT;
                attrs[na].format = vl.att[i].format;
                attrs[na].offset = vl.att[i].offset;
                attrs[na].shaderLocation = i;
                na++;
                n++;
            }
        bufs[s].attributeCount = n;
    }
    WGPURenderPipelineDescriptor &pd = b.pd;
    pd = WGPU_RENDER_PIPELINE_DESCRIPTOR_INIT;
    pd.layout = E.layout[fs->cubeMask];
    pd.vertex.module = vs->module;
    pd.vertex.entryPoint = SV("main");
    pd.vertex.bufferCount = vl.nbuf;
    pd.vertex.buffers = bufs;
    pd.primitive.topology = kTopo[ps.topology];
    bool strip = ps.topology == TOPO_TRIANGLE_STRIP || ps.topology == TOPO_LINE_STRIP;
    pd.primitive.stripIndexFormat = strip && stripIndexed ? idxFormat : WGPUIndexFormat_Undefined;
    pd.primitive.frontFace = ps.cull == CULL_CW ? WGPUFrontFace_CCW : WGPUFrontFace_CW;
    pd.primitive.cullMode = ps.cull == CULL_NONE ? WGPUCullMode_None : WGPUCullMode_Back;

    WGPUDepthStencilState &dss = b.dss;
    dss = WGPU_DEPTH_STENCIL_STATE_INIT;
    if (d) {
        dss.format = df;
        bool test = ps.depthTest != 0;
        dss.depthWriteEnabled = test && ps.depthWrite ? WGPUOptionalBool_True : WGPUOptionalBool_False;
        dss.depthCompare = test ? kCmp[ps.depthFunc & 7] : WGPUCompareFunction_Always;
        if (ps.stencilEnable && dStencil) {
            WGPUStencilFaceState f = {kCmp[ps.stencilFunc & 7], kSop[ps.stencilFail & 7], kSop[ps.stencilDepthFail & 7],
                                      kSop[ps.stencilPass & 7]};
            dss.stencilFront = dss.stencilBack = f;
            dss.stencilReadMask = ps.stencilReadMask;
            dss.stencilWriteMask = ps.stencilWriteMask;
        } else {
            WGPUStencilFaceState f = {WGPUCompareFunction_Always, WGPUStencilOperation_Keep, WGPUStencilOperation_Keep,
                                      WGPUStencilOperation_Keep};
            dss.stencilFront = dss.stencilBack = f;
            dss.stencilReadMask = 0xFFFFFFFFu;
            dss.stencilWriteMask = 0;
        }
        pd.depthStencil = &dss;
    }
    WGPUBlendState &bs = b.bs;
    WGPUColorTargetState &ct = b.ct;
    WGPUFragmentState &fsd = b.fsd;
    bs = WGPU_BLEND_STATE_INIT;
    ct = WGPU_COLOR_TARGET_STATE_INIT;
    fsd = WGPU_FRAGMENT_STATE_INIT;
    ct.format = cf;   // Undefined = no colour attachment: a null target, the shader's output is ignored
    ct.writeMask = ps.colorWriteMask;
    if (c && ps.blendEnable) {
        WGPUBlendOperation op = kBop[ps.blendOp % 5];
        bool minmax = op == WGPUBlendOperation_Min || op == WGPUBlendOperation_Max;   // factors must be One then
        bs.color.operation = bs.alpha.operation = op;
        bs.color.srcFactor = minmax ? WGPUBlendFactor_One : kBlend[ps.srcBlend % 15];
        bs.color.dstFactor = minmax ? WGPUBlendFactor_One : kBlend[ps.dstBlend % 15];
        bs.alpha.srcFactor = minmax ? WGPUBlendFactor_One : kBlendAlpha[ps.srcBlend % 15];
        bs.alpha.dstFactor = minmax ? WGPUBlendFactor_One : kBlendAlpha[ps.dstBlend % 15];
        ct.blend = &bs;
    }
    fsd.module = fs->module;
    fsd.entryPoint = SV("main");
    fsd.targetCount = 1;
    fsd.targets = &ct;
    pd.fragment = &fsd;
}

// ---- (wb9) asynchronous pipelines and the pipeline list ----
// $B3_WEBGPU_ASYNCPIPE (default 1): a pipeline of the game's shaders that is not there yet is created with
// createRenderPipelineAsync and the draws that need it are left out until it is ready (a frame or a few without that
// object, as natively a pipeline's first use costs a frame; here the browser compiles it on its own threads instead of
// holding up the queue: Chrome's GPU process stalled every frame behind a synchronous compile, ~20-300 ms at the race
// start). The renderer's own pipelines (post chain, clears) stay synchronous. 0 = every pipeline synchronous (wb8).
// $B3_WEBGPU_PREWARM (default 1): every game pipeline any session created is listed, with its two shaders' WGSL, in
// saves/_cache/webgpu_pipelines.bin (the saves' server endpoint, else the browser's OPFS: browserfs.cpp); at start-up
// the list's shaders and pipelines are created asynchronously, so a later session meets them ready. The list is
// written from a helper thread 4 s after the last new pipeline (a synchronous upload of ~1 MB must not stall frames).
// 0 = neither read nor written; 2 = written, not read.
int AsyncPipeMode()
{
    static int v = -1;
    if (v < 0)
        v = getenv("B3_WEBGPU_ASYNCPIPE") && *getenv("B3_WEBGPU_ASYNCPIPE") ? atoi(getenv("B3_WEBGPU_ASYNCPIPE")) : 1;
    return v;
}
int PrewarmMode()
{
    static int v = -1;
    if (v < 0)
        v = getenv("B3_WEBGPU_PREWARM") && *getenv("B3_WEBGPU_PREWARM") ? atoi(getenv("B3_WEBGPU_PREWARM")) : 1;
    return v;
}

struct WarmEntry {
    std::string state;   // PipelineState with vs / ps zeroed
    uint64_t vs, fs;     // ShaderRec::hash
    uint32_t cf, df;
    uint8_t strip;
};
std::vector<WarmEntry> g_warm;
std::unordered_map<std::string, bool> g_warmSeen;   // state + hashes + formats
bool g_warmDirty;
std::atomic<bool> g_warmSaving;
double g_lastNewPipe;
const char kWarmPath[] = "saves/_cache/webgpu_pipelines.bin";
const uint32_t kWarmVersion = 1;

std::string PipeKey(const PipelineState &psZeroed, ShaderRec *vs, ShaderRec *fs, WGPUTextureFormat cf, WGPUTextureFormat df,
                    uint8_t strip)
{
    std::string key((const char *)&psZeroed, sizeof psZeroed);
    key.append((const char *)&vs, sizeof vs);
    key.append((const char *)&fs, sizeof fs);
    key.append((const char *)&cf, sizeof cf);
    key.append((const char *)&df, sizeof df);
    key.push_back((char)strip);
    return key;
}

void NoteWarm(const PipelineState &psZeroed, ShaderRec *vs, ShaderRec *fs, WGPUTextureFormat cf, WGPUTextureFormat df,
              uint8_t strip)
{
    if (!PrewarmMode() || !vs->game || !fs->game)
        return;
    WarmEntry w;
    w.state.assign((const char *)&psZeroed, sizeof psZeroed);
    w.vs = vs->hash;
    w.fs = fs->hash;
    w.cf = (uint32_t)cf;
    w.df = (uint32_t)df;
    w.strip = strip;
    std::string k = w.state;
    k.append((const char *)&w.vs, 8);
    k.append((const char *)&w.fs, 8);
    k.append((const char *)&w.cf, 4);
    k.append((const char *)&w.df, 4);
    k.push_back((char)strip);
    if (g_warmSeen.emplace(k, true).second) {
        g_warm.push_back(w);
        g_warmDirty = true;
        g_lastNewPipe = Now();
    }
}

struct AsyncPipe {
    std::string key;
    double t0;
    bool warm;
};
void OnPipelineAsync(WGPUCreatePipelineAsyncStatus status, WGPURenderPipeline pipeline, WGPUStringView message,
                     void *u1, void *)
{
    AsyncPipe *a = (AsyncPipe *)u1;
    auto it = E.pipelines.find(a->key);
    if (status != WGPUCreatePipelineAsyncStatus_Success) {
        static int n;
        if (n++ < 20)
            Log("async pipeline failed (%d): %.*s", (int)status, (int)message.length, message.data ? message.data : "");
        if (pipeline)
            wgpuRenderPipelineRelease(pipeline);
        pipeline = NULL;
    }
    if (it != E.pipelines.end()) {
        it->second.p = pipeline;
        it->second.pending = false;
    } else if (pipeline) {
        wgpuRenderPipelineRelease(pipeline);
    }
    if (P.on > 0) {
        P.pipesAsync++;
        P.asyncPipeMs += Now() - a->t0;
        if (a->warm)
            P.pipesWarm++;
    }
    delete a;
}

void CreatePipelineAsync(const std::string &key, const PipeDesc &b, bool warm)
{
    Exec::PipeEntry &e = E.pipelines[key];
    e.p = NULL;
    e.pending = true;
    AsyncPipe *a = new AsyncPipe{key, Now(), warm};
    WGPUCreateRenderPipelineAsyncCallbackInfo ci = WGPU_CREATE_RENDER_PIPELINE_ASYNC_CALLBACK_INFO_INIT;
    ci.mode = WGPUCallbackMode_AllowSpontaneous;
    ci.callback = OnPipelineAsync;
    ci.userdata1 = a;
    wgpuDeviceCreateRenderPipelineAsync(E.device, &b.pd, ci);
}

WGPURenderPipeline GetPipeline(const PipelineState &psIn, ShaderRec *vs, ShaderRec *fs, const VLayout &vl, Tex *c,
                               Tex *d, bool stripIndexed, WGPUIndexFormat idxFormat)
{
    PipelineState ps = psIn;
    ps.vs = ps.ps = 0;
    WGPUTextureFormat cf = c ? c->fmt : WGPUTextureFormat_Undefined, df = d ? d->fmt : WGPUTextureFormat_Undefined;
    uint8_t strip = stripIndexed ? (uint8_t)(1 + idxFormat) : 0;
    std::string key = PipeKey(ps, vs, fs, cf, df, strip);
    auto it = E.pipelines.find(key);
    if (it != E.pipelines.end()) {
        if (it->second.pending && P.on > 0) {
            P.pipesMissing++;
            P.fr.missing++;
        }
        return it->second.p;   // NULL while an asynchronous creation is pending: the draw is left out
    }
    PipeDesc b;
    FillPipeDesc(b, ps, vs, fs, vl, cf, df, strip);
    NoteWarm(ps, vs, fs, cf, df, strip);
    if (AsyncPipeMode() && vs->game && fs->game) {
        CreatePipelineAsync(key, b, false);
        if (P.on > 0) {
            P.pipesMissing++;
            P.fr.missing++;
            P.fr.pipesAsync++;
        }
        return NULL;
    }
    double t0 = P.on > 0 ? Now() : 0;
    WGPURenderPipeline p = wgpuDeviceCreateRenderPipeline(E.device, &b.pd);
    Exec::PipeEntry &e = E.pipelines[key];
    e.p = p;
    e.pending = false;
    if (P.on > 0) {
        P.pipes++;
        P.pipeMs += Now() - t0;
        P.fr.pipes++;
        P.fr.pipeMs += Now() - t0;
    }
    return p;
}

// The list: "B3WP", version, sizeof(PipelineState), shader count, pipeline count; per shader: hash (8), stage (4),
// length (4), WGSL; per pipeline: vs hash, fs hash (8 each), colour / depth format (4 each), strip (1), the state.
void PutU32(std::string &s, uint32_t v) { s.append((const char *)&v, 4); }
void PutU64(std::string &s, uint64_t v) { s.append((const char *)&v, 8); }

void SaveWarm()
{
    if (!g_warmDirty || g_warmSaving || PrewarmMode() == 0 || Now() - g_lastNewPipe < 4000.0)
        return;
    g_warmDirty = false;
    std::string *blob = new std::string("B3WP");
    std::vector<ShaderRec *> shaders;
    std::unordered_map<uint64_t, bool> have;
    for (const WarmEntry &w : g_warm)
        for (uint64_t h : {w.vs, w.fs})
            if (!have.count(h)) {
                auto f = g_shaderByHash.find(h);
                if (f == g_shaderByHash.end())
                    continue;
                have[h] = true;
                shaders.push_back(f->second);
            }
    PutU32(*blob, kWarmVersion);
    PutU32(*blob, (uint32_t)sizeof(PipelineState));
    PutU32(*blob, (uint32_t)shaders.size());
    PutU32(*blob, (uint32_t)g_warm.size());
    for (ShaderRec *s : shaders) {
        PutU64(*blob, s->hash);
        PutU32(*blob, s->stage);
        PutU32(*blob, (uint32_t)s->text.size());
        blob->append(s->text);
    }
    for (const WarmEntry &w : g_warm) {
        PutU64(*blob, w.vs);
        PutU64(*blob, w.fs);
        PutU32(*blob, w.cf);
        PutU32(*blob, w.df);
        blob->push_back((char)w.strip);
        blob->append(w.state);
    }
    Log("pipeline list: %u pipelines, %u shaders, %u KB -> %s", (unsigned)g_warm.size(), (unsigned)shaders.size(),
        (unsigned)(blob->size() / 1024), kWarmPath);
    g_warmSaving = true;
    // the file system calls and the upload (a synchronous XHR in __wrap_fclose) on a thread of their own
    pthread_t th;
    pthread_attr_t at;
    pthread_attr_init(&at);
    pthread_attr_setdetachstate(&at, PTHREAD_CREATE_DETACHED);
    if (pthread_create(&th, &at, [](void *p) -> void * {
            std::string *b = (std::string *)p;
            mkdir("saves", 0777);
            mkdir("saves/_cache", 0777);
            if (FILE *f = fopen(kWarmPath, "wb")) {
                fwrite(b->data(), 1, b->size(), f);
                fclose(f);
            }
            delete b;
            g_warmSaving = false;
            return NULL;
        }, blob) != 0) {
        delete blob;
        g_warmSaving = false;
    }
    pthread_attr_destroy(&at);
}

void ParseWarm(const std::string &b, const char *what);

extern "C" int b3_http_get(const char *url, void *dest, int cap);   // port/web/shell/browserio.js (synchronous XHR)

// The session's list (saves/_cache), then the site's seed (webgpu_seed.bin beside index.html, if the site has one:
// tools/webbuild.py --site copies <web out>/webgpu_seed.bin; a list another session wrote, so a first session of a
// new browser profile starts warm too). Both are merged; shaders and pipelines already started are skipped.
void LoadWarm()
{
    if (PrewarmMode() != 1)
        return;
    if (FILE *f = fopen(kWarmPath, "rb")) {
        std::string b;
        char buf[65536];
        size_t n;
        while ((n = fread(buf, 1, sizeof buf, f)) > 0)
            b.append(buf, n);
        fclose(f);
        ParseWarm(b, kWarmPath);
    }
    size_t before = g_warm.size();
    if (getenv("B3_WEBGPU_SEED") == NULL || atoi(getenv("B3_WEBGPU_SEED")) != 0) {   // ?B3_WEBGPU_SEED=0: no seed
        std::vector<char> buf(4 << 20);   // the benchmark's seed is 270 KB
        int got = b3_http_get("webgpu_seed.bin", buf.data(), (int)buf.size());
        if (got > 16)
            ParseWarm(std::string(buf.data(), got), "webgpu_seed.bin");
    }
    if (g_warm.size() > before) {   // the seed's new entries go into this browser's list at the next save
        g_warmDirty = true;
        g_lastNewPipe = Now();
    }
}

void ParseWarm(const std::string &b, const char *what)
{
    size_t at = 0;
    auto u32 = [&](uint32_t &v) { if (at + 4 > b.size()) return false; memcpy(&v, b.data() + at, 4); at += 4; return true; };
    auto u64 = [&](uint64_t &v) { if (at + 8 > b.size()) return false; memcpy(&v, b.data() + at, 8); at += 8; return true; };
    uint32_t ver = 0, psz = 0, ns = 0, np = 0;
    if (b.compare(0, 4, "B3WP") != 0 || (at = 4, !u32(ver) || !u32(psz) || !u32(ns) || !u32(np)) || ver != kWarmVersion ||
        psz != sizeof(PipelineState)) {
        Log("pipeline list: %s is of another build (ignored)", what);
        return;
    }
    double t0 = Now();
    uint32_t shaders = 0, pipes = 0;
    for (uint32_t i = 0; i < ns; i++) {
        uint64_t h;
        uint32_t stage, len;
        if (!u64(h) || !u32(stage) || !u32(len) || at + len > b.size())
            return;
        std::string text(b.data() + at, len);
        at += len;
        if (ShaderHash(stage, text.c_str()) != h)
            continue;
        ShaderRec *s = MakeShader(stage, text.c_str());
        s->game = true;
        shaders++;
    }
    for (uint32_t i = 0; i < np; i++) {
        WarmEntry w;
        if (!u64(w.vs) || !u64(w.fs) || !u32(w.cf) || !u32(w.df) || at + 1 + psz > b.size())
            return;
        w.strip = (uint8_t)b[at++];
        w.state.assign(b.data() + at, psz);
        at += psz;
        auto vs = g_shaderByHash.find(w.vs), fs = g_shaderByHash.find(w.fs);
        if (vs == g_shaderByHash.end() || fs == g_shaderByHash.end())
            continue;
        PipelineState ps;
        memcpy(&ps, w.state.data(), sizeof ps);
        NoteWarm(ps, vs->second, fs->second, (WGPUTextureFormat)w.cf, (WGPUTextureFormat)w.df, w.strip);
        std::string key = PipeKey(ps, vs->second, fs->second, (WGPUTextureFormat)w.cf, (WGPUTextureFormat)w.df, w.strip);
        if (E.pipelines.count(key))
            continue;
        VLayout vl;
        BuildLayout(ps, vs->second->uintMask, vl);
        PipeDesc d;
        FillPipeDesc(d, ps, vs->second, fs->second, vl, (WGPUTextureFormat)w.cf, (WGPUTextureFormat)w.df, w.strip);
        CreatePipelineAsync(key, d, true);
        pipes++;
    }
    g_warmDirty = false;   // nothing new yet
    P.warmLoaded += pipes;
    Log("pipeline list: %u shaders and %u pipelines from %s started (%.1f ms)", shaders, pipes, what, Now() - t0);
}

// ---- drawing ----
const float kDefaults[16][4] = {{0, 0, 0, 1}, {0, 0, 0, 1}, {0, 0, 0, 1}, {1, 1, 1, 1}, {0, 0, 0, 0}, {0, 0, 0, 1},
                                {0, 0, 0, 1}, {1, 1, 1, 1}, {0, 0, 0, 0}, {0, 0, 0, 1}, {0, 0, 0, 1}, {0, 0, 0, 1},
                                {0, 0, 0, 1}, {0, 0, 0, 1}, {0, 0, 0, 1}, {0, 0, 0, 1}};

// The draw's bytes are appended to the stage; returns the offset of an aligned block of `bytes`
uint32_t StagePlace(uint32_t bytes, uint32_t align)
{
    uint32_t off = AlignUp((uint32_t)E.stage.size(), align);
    E.stage.resize((size_t)off + bytes, 0);
    return off;
}

// $B3_WEBGPU_TRACE=1: how many DoDraw calls ended where (logged every 300 presents): 0 calls, 1 no module / no
// vertices, 2 no target, 3 scissor empty, 4 no pass, 5 ring, 6 no pipeline, 7 recorded
uint32_t g_drawEnd[8];

void DoDrawInner(const DrawArgs &a, int *end);

void DoDraw(const DrawArgs &a)
{
    int end = 7;
    g_drawEnd[0]++;
    static int diag = -1;
    if (diag < 0) {
        const char *e = getenv("B3_WEBGPU_TESTCLEAR");
        diag = e && *e ? atoi(e) : 0;
    }
    if (diag == 4 && E.clearPS[1] && a.fs != E.clearPS[1] && a.vs != E.postVS) {
        // diagnostic 4: every game draw keeps its vertex shader and state but writes solid magenta (is the picture
        // black because of the pixel shader / textures, or because nothing is rasterised?)
        DrawArgs b = a;
        static const float magenta[8] = {1, 0, 1, 1, 0, 0, 0, 0};
        b.fs = E.clearPS[1];
        b.psConst = (const uint8_t *)magenta;
        b.psBytes = sizeof magenta;
        DoDrawInner(b, &end);
        g_drawEnd[end]++;
        return;
    }
    if (diag == 6 && E.clearPS[1] && a.fs != E.clearPS[1] && a.vs != E.postVS) {
        // diagnostic 6: the game's vertex data and layout (attribute 0 read as x, y in pixels of a 640 x 480 screen),
        // a minimal vertex shader that uses no constants, a magenta pixel shader
        static ShaderRec *dbgVS;
        if (!dbgVS)
            dbgVS = MakeShader(STAGE_VERTEX,
                               "struct VOut { @builtin(position) pos: vec4f, @location(0) uv: vec2f };\n"
                               "struct VIn { @location(0) v0: vec4f };\n"
                               "@vertex fn main(vin: VIn) -> VOut { var o: VOut; o.uv = vec2f(0.0);\n"
                               "  o.pos = vec4f(vin.v0.x / 320.0 - 1.0, 1.0 - vin.v0.y / 240.0, 0.5, 1.0); return o; }\n");
        DrawArgs b = a;
        static const float magenta[8] = {1, 0, 1, 1, 0, 0, 0, 0};
        b.vs = dbgVS;
        b.fs = E.clearPS[1];
        b.psConst = (const uint8_t *)magenta;
        b.psBytes = sizeof magenta;
        DoDrawInner(b, &end);
        g_drawEnd[end]++;
        return;
    }
    if ((diag == 20 || diag == 21) && E.clearPS[1] && a.fs != E.clearPS[1] && a.vs != E.postVS) {
        // diagnostic 20: every game draw uses the vertex shader in saves/_test/vs.wgsl (loaded once) and a magenta pixel
        // shader: bisect a shader's text in the browser without a rebuild
        static ShaderRec *v;
        static bool tried;
        if (!tried) {
            tried = true;
            if (FILE *f = fopen("saves/_test/vs.wgsl", "rb")) {
                std::string s;
                char buf[4096];
                size_t n;
                while ((n = fread(buf, 1, sizeof buf, f)) > 0)
                    s.append(buf, n);
                fclose(f);
                v = MakeShader(STAGE_VERTEX, s.c_str());
                Log("diagnostic 20: vertex shader from saves/_test/vs.wgsl (%u bytes)", (unsigned)s.size());
            } else {
                Log("diagnostic 20: no saves/_test/vs.wgsl");
            }
        }
        if (v) {
            DrawArgs b = a;
            static const float magenta[8] = {1, 0, 1, 1, 0, 0, 0, 0};
            b.vs = v;
            b.fs = E.clearPS[1];
            static ShaderRec *pass;   // diagnostic 21: the pixel shader returns the vertex shader's d0 (a probe value as colour)
            if (diag == 21) {
                if (!pass)
                    pass = MakeShader(STAGE_PIXEL,
                                      "struct VOut { @builtin(position) pos: vec4f, @location(0) d0: vec4f, @location(1) d1: vec4f,\n"
                                      "  @location(2) t0: vec4f, @location(3) t1: vec4f, @location(4) t2: vec4f, @location(5) t3: vec4f,\n"
                                      "  @location(6) fog: vec4f };\n"
                                      "@fragment fn main(i: VOut) -> @location(0) vec4f { return vec4f(i.d0.rgb, 1.0); }\n");
                b.fs = pass;
                b.psBytes = 0;
                b.psConst = NULL;
            } else {
                b.psConst = (const uint8_t *)magenta;
                b.psBytes = sizeof magenta;
            }
            DoDrawInner(b, &end);
            g_drawEnd[end]++;
            return;
        }
    }
    if (diag == 12 && E.clearPS[1] && a.fs != E.clearPS[1] && a.vs != E.postVS) {
        // diagnostic 12: mode 8 with the pretransformed shader's real z (p.z * xd[0].z * w)
        static ShaderRec *v;
        if (!v)
            v = MakeShader(
                STAGE_VERTEX,
                "struct VSC { c: array<vec4f, 192>, xd: array<vec4f, 28> };\n"
                "@group(0) @binding(0) var<uniform> vsc: VSC;\n"
                "struct VOut { @builtin(position) pos: vec4f, @location(0) uv: vec2f };\n"
                "struct VIn { @location(0) v0: vec4f };\n"
                "@vertex fn main(vin: VIn) -> VOut { var o: VOut; o.uv = vec2f(0.0);\n"
                "  let p = vin.v0; let w = 1.0 / p.w;\n"
                "  o.pos = vec4f((p.x * vsc.xd[0].x - 1.0) * w, -((p.y * vsc.xd[0].y - 1.0) * w), p.z * vsc.xd[0].z * w, w);\n"
                "  return o; }\n");
        DrawArgs b = a;
        static const float magenta[8] = {1, 0, 1, 1, 0, 0, 0, 0};
        b.vs = v;
        b.fs = E.clearPS[1];
        b.psConst = (const uint8_t *)magenta;
        b.psBytes = sizeof magenta;
        DoDrawInner(b, &end);
        g_drawEnd[end]++;
        return;
    }
    if ((diag == 10 || diag == 11) && E.clearPS[1] && a.fs != E.clearPS[1] && a.vs != E.postVS) {
        // diagnostics 10 / 11: the pretransformed shader's inputs (v0, v3, v9) and, for 11, its eight outputs, with a
        // trivial body (position from v0 and the xd constants; the colour and texcoord only influence w by 0 * x)
        static ShaderRec *dbg[2];
        ShaderRec *&v = dbg[diag - 10];
        if (!v) {
            std::string s =
                "struct VSC { c: array<vec4f, 192>, xd: array<vec4f, 28> };\n"
                "@group(0) @binding(0) var<uniform> vsc: VSC;\n";
            if (diag == 10)
                s += "struct VOut { @builtin(position) pos: vec4f, @location(0) uv: vec2f };\n";
            else
                s += "struct VOut { @builtin(position) pos: vec4f, @location(0) d0: vec4f, @location(1) d1: vec4f,\n"
                     "  @location(2) t0: vec4f, @location(3) t1: vec4f, @location(4) t2: vec4f, @location(5) t3: vec4f,\n"
                     "  @location(6) fog: vec4f };\n";
            s += "struct VIn { @location(0) v0: vec4f, @location(3) v3: vec4f, @location(9) v9: vec4f };\n"
                 "@vertex fn main(vin: VIn) -> VOut { var o: VOut;\n"
                 "  let w = 1.0 + 0.0 * (vin.v3.x + vin.v9.x);\n"
                 "  o.pos = vec4f((vin.v0.x * vsc.xd[0].x - 1.0) * w, -((vin.v0.y * vsc.xd[0].y - 1.0) * w), 0.5 * w, w);\n";
            if (diag == 10)
                s += "  o.uv = vec2f(0.0); return o; }\n";
            else
                s += "  o.d0 = vin.v3; o.d1 = vec4f(0.0); o.t0 = vec4f(vin.v9.xy, 1.0, 0.0); o.t1 = vec4f(0.0);\n"
                     "  o.t2 = vec4f(0.0); o.t3 = vec4f(0.0); o.fog = vec4f(0.0); return o; }\n";
            v = MakeShader(STAGE_VERTEX, s.c_str());
        }
        DrawArgs b = a;
        static const float magenta[8] = {1, 0, 1, 1, 0, 0, 0, 0};
        b.vs = v;
        b.fs = E.clearPS[1];
        b.psConst = (const uint8_t *)magenta;
        b.psBytes = sizeof magenta;
        DoDrawInner(b, &end);
        g_drawEnd[end]++;
        return;
    }
    if ((diag == 7 || diag == 8 || diag == 9) && E.clearPS[1] && a.fs != E.clearPS[1] && a.vs != E.postVS) {
        // diagnostics 7 / 8 / 9: like 6, with the game's vertex-constant block: 7 reads xd[0].xy (the screen scale) as the
        // pretransformed shader does, 8 also runs its IsNan / IsInf / select, 9 outputs xd[0].x * 1000 as a colour
        // switch (magenta where the constant is non-zero)
        static ShaderRec *dbg[3];
        ShaderRec *&v = dbg[diag - 7];
        if (!v) {
            std::string s =
                "struct VSC { c: array<vec4f, 192>, xd: array<vec4f, 28> };\n"
                "@group(0) @binding(0) var<uniform> vsc: VSC;\n"
                "struct VOut { @builtin(position) pos: vec4f, @location(0) uv: vec2f };\n"
                "struct VIn { @location(0) v0: vec4f };\n"
                "fn IsInf(x: f32) -> bool { return (bitcast<u32>(x) & 0x7fffffffu) == 0x7f800000u; }\n"
                "fn IsNan(x: f32) -> bool { return (bitcast<u32>(x) & 0x7fffffffu) > 0x7f800000u; }\n"
                "@vertex fn main(vin: VIn) -> VOut { var o: VOut; o.uv = vec2f(0.0);\n";
            if (diag == 7)
                s += "  o.pos = vec4f(vin.v0.x * vsc.xd[0].x - 1.0, -(vin.v0.y * vsc.xd[0].y - 1.0), 0.5, 1.0); return o; }\n";
            else if (diag == 8)
                s += "  let p = vin.v0; let rhw = p.w;\n"
                     "  let pw = select(1.0 / rhw, 1.0, rhw == 0.0 || IsInf(rhw));\n"
                     "  var w = pw; if (w == 0.0 || IsInf(w) || IsNan(w)) { w = 1.0; }\n"
                     "  o.pos = vec4f((p.x * vsc.xd[0].x - 1.0) * w, -((p.y * vsc.xd[0].y - 1.0) * w), 0.5 * w, w); return o; }\n";
            else
                s += "  let k = select(0.0, 1.0, vsc.xd[0].x != 0.0 && vsc.xd[0].y != 0.0);\n"
                     "  o.pos = vec4f(vin.v0.x / 320.0 - 1.0, 1.0 - vin.v0.y / 240.0, 0.5, 1.0 / max(k, 0.0001) * 1.0); return o; }\n";
            v = MakeShader(STAGE_VERTEX, s.c_str());
        }
        DrawArgs b = a;
        static const float magenta[8] = {1, 0, 1, 1, 0, 0, 0, 0};
        b.vs = v;
        b.fs = E.clearPS[1];
        b.psConst = (const uint8_t *)magenta;
        b.psBytes = sizeof magenta;
        DoDrawInner(b, &end);
        g_drawEnd[end]++;
        return;
    }
    if (diag == 5 && E.clearPS[1] && a.fs != E.clearPS[1] && a.vs != E.postVS) {
        // diagnostic 5: like 4, but the vertex shader is the full-screen triangle's too: the game's pipeline state, vertex
        // layout, target and depth buffer, nothing of its shaders, vertex data or constants
        DrawArgs b = a;
        static const float magenta[8] = {1, 0, 1, 1, 0, 0, 0, 0};
        b.vs = E.postVS;
        b.fs = E.clearPS[1];
        b.psConst = (const uint8_t *)magenta;
        b.psBytes = sizeof magenta;
        b.vertexCount = 3;
        b.indices = NULL;
        DoDrawInner(b, &end);
        g_drawEnd[end]++;
        return;
    }
    if (P.on > 0) {
        double t0 = Now();
        DoDrawInner(a, &end);
        P.drawMs += Now() - t0;
        P.draws++;
    } else {
        DoDrawInner(a, &end);
    }
    g_drawEnd[end]++;
}

void DoDrawInner(const DrawArgs &a, int *end)
{
    if (!a.vs || !a.fs || !a.vs->module || !a.fs->module || !a.vertexCount) {
        *end = 1;
        return;
    }
    uint32_t tw, th;
    TargetSize(&tw, &th);
    if (!tw || !th) {
        *end = 2;
        return;
    }
    // the scissor, clipped to the target
    int32_t x0 = a.scissor.x < 0 ? 0 : a.scissor.x, y0 = a.scissor.y < 0 ? 0 : a.scissor.y;
    int32_t x1 = a.scissor.x + a.scissor.w, y1 = a.scissor.y + a.scissor.h;
    if (x1 > (int32_t)tw) x1 = (int32_t)tw;
    if (y1 > (int32_t)th) y1 = (int32_t)th;
    if (x1 <= x0 || y1 <= y0) {
        *end = 3;
        return;
    }

    static int cdump = -1;   // $B3_WEBGPU_TRACE=3: the vertex constants c[191], c[58], c[59], xd[0] of the first draws
    if (cdump < 0) {
        const char *t = getenv("B3_WEBGPU_TRACE");
        cdump = t && *t == '3' ? 0 : 1000;
    }
    static int cdump2, cdump3;
    if (cdump >= 6 && cdump < 1000 && cdump2 < 12 && a.vsConst && a.vs != E.postVS && a.vertexCount <= 6 && ++cdump3 % 40 == 1) {
        Log("trace: small draw: vsBytes %u vcount %u", a.vsBytes, a.vertexCount);
        const float *c = (const float *)a.vsConst;
        Log("trace: late draw %u: c191 %g %g %g %g | c58 %g %g %g %g | c59 %g %g %g %g | xd0 %g %g %g %g", g_drawEnd[0], c[191 * 4],
            c[191 * 4 + 1], c[191 * 4 + 2], c[191 * 4 + 3], c[58 * 4], c[58 * 4 + 1], c[58 * 4 + 2], c[58 * 4 + 3], c[59 * 4],
            c[59 * 4 + 1], c[59 * 4 + 2], c[59 * 4 + 3], c[192 * 4], c[192 * 4 + 1], c[192 * 4 + 2], c[192 * 4 + 3]);
        cdump2++;
    }
    if (cdump < 6 && a.vsConst && a.vsBytes >= 3520 && a.vs != E.postVS) {
        const float *c = (const float *)a.vsConst;
        Log("trace: draw %d: vsBytes %u c191 %g %g %g %g | c58 %g %g %g %g | c59 %g %g %g %g | xd0 %g %g %g %g", cdump, a.vsBytes,
            c[191 * 4], c[191 * 4 + 1], c[191 * 4 + 2], c[191 * 4 + 3], c[58 * 4], c[58 * 4 + 1], c[58 * 4 + 2], c[58 * 4 + 3],
            c[59 * 4], c[59 * 4 + 1], c[59 * 4 + 2], c[59 * 4 + 3], c[192 * 4], c[192 * 4 + 1], c[192 * 4 + 2], c[192 * 4 + 3]);
        cdump++;
    }
    VLayout vl;
    BuildLayout(*a.ps, a.vs->uintMask, vl);
    if (cdump >= 1 && cdump < 8 && cdump != 1000 && a.vs != E.postVS) {   // TRACE=3: the vertex layout of those draws
        char s[500];
        int n = snprintf(s, sizeof s, "trace: layout: nbuf %u topo %d vcount %u indexed %d |", vl.nbuf, (int)a.ps->topology,
                         a.vertexCount, a.indices != NULL);
        for (uint32_t b = 0; b < vl.nbuf && n < 400; b++)
            n += snprintf(s + n, sizeof s - n, " buf%u{stream %d stride %u src %u repack %d}", b, vl.buf[b].stream, vl.buf[b].stride,
                          vl.buf[b].srcStride, (int)vl.buf[b].repack);
        for (uint32_t i = 0; i < 4 && n < 450; i++)
            n += snprintf(s + n, sizeof s - n, " att%u{slot %u fmt %d off %u}", i, vl.att[i].slot, (int)vl.att[i].format,
                          vl.att[i].offset);
        Log("%s", s);
        cdump++;
    }
    bool fan = a.ps->topology == TOPO_TRIANGLE_FAN;
    bool strip = a.ps->topology == TOPO_TRIANGLE_STRIP || a.ps->topology == TOPO_LINE_STRIP;
    bool indexed = a.indices != NULL;
    bool index32 = false;

    // --- stage the draw's data: [vs constants][ps constants][vertex streams][constant attributes][indices] ---
    // (wb8, B3_WEBGPU_BATCH bit 2) a constant block equal to the last one uploaded in this submit is not staged again:
    // the draw binds that one (vsAt / psAt: its ring offset; -1 = staged here, at stage offset vsOff / psOff)
    E.stage.clear();
    int64_t vsAt = -1, psAt = -1;
    uint32_t vsOff = 0, psOff = 0;
    {
        static uint8_t vsBlk[kVsBytes], psBlk[kPsBytes];
        uint32_t vb = a.vsConst ? (a.vsBytes < kVsBytes ? a.vsBytes : kVsBytes) : 0;
        uint32_t pb = a.psConst ? (a.psBytes < kPsBytes ? a.psBytes : kPsBytes) : 0;
        if (vb) memcpy(vsBlk, a.vsConst, vb);
        memset(vsBlk + vb, 0, kVsBytes - vb);
        if (pb) memcpy(psBlk, a.psConst, pb);
        memset(psBlk + pb, 0, kPsBytes - pb);
        bool dedupe = (Batch() & 2) != 0;
        if (dedupe && E.lastVsOff >= 0 && !memcmp(vsBlk, E.lastVs, kVsBytes))
            vsAt = E.lastVsOff;
        else {
            vsOff = StagePlace(kVsAligned, 256);
            memcpy(E.stage.data() + vsOff, vsBlk, kVsBytes);
        }
        if (dedupe && E.lastPsOff >= 0 && !memcmp(psBlk, E.lastPs, kPsBytes))
            psAt = E.lastPsOff;
        else {
            psOff = StagePlace(kPsAligned, 256);
            memcpy(E.stage.data() + psOff, psBlk, kPsBytes);
        }
    }
    uint32_t slotOff[kMaxSlots] = {}, slotBytes[kMaxSlots] = {};
    // (wb9, B3_WEBGPU_BATCH bit 8) the one stream with a stride is placed at a multiple of its stride from the ring's
    // start (predBase: where this draw's block will start unless the ring fills first), the constant stream reuses the
    // last equal block of this submit (constAt: its ring offset)
    uint64_t predBase = (E.ringOff + 255) & ~(uint64_t)255;
    int vbSlot = -1;
    int64_t constAt[kMaxSlots];
    for (uint32_t s = 0; s < kMaxSlots; s++)
        constAt[s] = -1;
    if (Batch() & 8) {
        int n = 0;
        for (uint32_t s = 0; s < vl.nbuf; s++)
            if (vl.buf[s].stream >= 0 && vl.buf[s].stride > 0) {
                vbSlot = (int)s;
                n++;
            }
        if (n != 1)
            vbSlot = -1;
    }
    for (uint32_t s = 0; s < vl.nbuf; s++) {
        const VLayout::Buf &b = vl.buf[s];
        if (b.stream < 0) {
            static uint8_t blk[256 + 256 + 16];
            const uint8_t *cs = a.constAttrs ? a.constAttrs : (const uint8_t *)kDefaults;
            memcpy(blk, cs, 256);
            memset(blk + 256, 0, sizeof blk - 256);
            for (uint32_t i = 0; i < kMaxAttributes; i++)   // converted constants (NOBGRAVTX) at 256 + i * 16
                if (vl.att[i].slot == s && vl.att[i].conv) {
                    float f[4] = {0, 0, 0, 1};
                    DecodeAttr(vl.att[i].src, cs + vl.att[i].srcOffset, f);
                    memcpy(blk + 256 + i * 16, f, 16);
                }
            slotBytes[s] = 256 + 256 + 16;
            if ((Batch() & 8) && E.lastConstOff >= 0 && !memcmp(blk, E.lastConst, sizeof blk)) {
                constAt[s] = E.lastConstOff;
                continue;
            }
            slotOff[s] = StagePlace(256 + 256 + 16, 16);
            memcpy(E.stage.data() + slotOff[s], blk, sizeof blk);
            continue;
        }
        const uint8_t *src = a.streams[b.stream];
        uint32_t bytes = a.streamBytes[b.stream];
        if ((int)s == vbSlot && !b.repack) {
            uint32_t off = AlignUp((uint32_t)E.stage.size(), 4);
            uint32_t r = (uint32_t)((predBase + off) % b.stride);
            if (r)
                off += b.stride - r;
            E.stage.resize((size_t)off + bytes + 16, 0);
            slotOff[s] = off;
            if (bytes && src)
                memcpy(E.stage.data() + off, src, bytes);
            slotBytes[s] = bytes + 16;
            continue;
        }
        if (!b.repack) {
            slotOff[s] = StagePlace(bytes + 16, 16);
            if (bytes && src)
                memcpy(E.stage.data() + slotOff[s], src, bytes);
            slotBytes[s] = bytes + 16;
            continue;
        }
        // repack: the game's vertex (rounded up to 4), then the converted attributes as floats
        uint32_t nv = b.srcStride ? bytes / b.srcStride : 1;
        uint32_t newBytes = nv * (b.stride ? b.stride : b.extra);
        if ((int)s == vbSlot) {   // (wb9) at a multiple of the stride from the ring's start, as above
            uint32_t off = AlignUp((uint32_t)E.stage.size(), 4);
            uint32_t r = (uint32_t)((predBase + off) % b.stride);
            if (r)
                off += b.stride - r;
            E.stage.resize((size_t)off + newBytes + 16, 0);
            slotOff[s] = off;
        } else {
            slotOff[s] = StagePlace(newBytes + 16, 16);
        }
        uint8_t *dst = E.stage.data() + slotOff[s];
        uint32_t dstStride = b.stride ? b.stride : b.extra;
        for (uint32_t v = 0; v < nv && src; v++) {
            const uint8_t *sv = src + (size_t)v * b.srcStride;
            uint8_t *dv = dst + (size_t)v * dstStride;
            if (b.srcStride)
                memcpy(dv, sv, b.srcStride);
            for (uint32_t i = 0; i < kMaxAttributes; i++) {
                const VLayout::Att &o = vl.att[i];
                if (o.slot != s || !o.conv)
                    continue;
                float f[4] = {0, 0, 0, 1};
                if (o.srcOffset + AttrBytes(o.src) <= (b.srcStride ? b.srcStride : bytes))
                    DecodeAttr(o.src, sv + o.srcOffset, f);
                memcpy(dv + o.offset, f, 4 * AttrComponents(o.src));
            }
        }
        slotBytes[s] = newBytes + 16;
    }
    uint32_t idxOff = 0, idxCount = 0, idxBytes = 0;
    if (fan) {
        uint32_t n = a.vertexCount;
        idxCount = n >= 3 ? (n - 2) * 3 : 0;
        index32 = n > 65535;
        idxBytes = idxCount * (index32 ? 4 : 2);
        if (!idxCount)
            return;
        idxOff = StagePlace(idxBytes, 4);
        for (uint32_t i = 0; i + 2 < n; i++) {
            uint32_t v[3] = {0, i + 1, i + 2};
            for (int k = 0; k < 3; k++) {
                uint32_t idx = indexed ? a.indices[v[k]] : v[k];
                if (index32)
                    memcpy(E.stage.data() + idxOff + (i * 3 + k) * 4, &idx, 4);
                else {
                    uint16_t i16 = (uint16_t)idx;
                    memcpy(E.stage.data() + idxOff + (i * 3 + k) * 2, &i16, 2);
                }
            }
        }
        indexed = true;
    } else if (indexed) {
        idxCount = a.vertexCount;
        idxBytes = idxCount * 2;
        idxOff = StagePlace(idxBytes, 4);
        memcpy(E.stage.data() + idxOff, a.indices, idxBytes);
    }
    uint32_t total = AlignUp((uint32_t)E.stage.size(), 4);
    E.stage.resize(total, 0);

    // --- the ring: a block that does not fit starts a new submit ---
    if (E.ringOff + total + 256 > kRingBytes) {
        EndPass();
        Submit();
        bool constReused = false;
        for (uint32_t s = 0; s < vl.nbuf; s++)
            constReused |= constAt[s] >= 0;
        if (vsAt >= 0 || psAt >= 0 || constReused || vbSlot >= 0) {
            // the deduplicated blocks were in the submitted ring / the stride alignment assumed the old ring offset:
            // stage again
            DoDrawInner(a, end);
            return;
        }
    }
    if (!EnsurePass()) {
        *end = 4;
        return;
    }
    E.ringOff = (E.ringOff + 255) & ~(uint64_t)255;
    uint64_t base = E.ringOff;
    if (base + total > kRingBytes) {
        Log("a draw's data (%u bytes) does not fit the upload ring", total);
        return;
    }
    E.ringOff += total;

    Tex *c = E.passColor, *d = E.passDepth;
    WGPUIndexFormat idxFmt = index32 ? WGPUIndexFormat_Uint32 : WGPUIndexFormat_Uint16;
    WGPURenderPipeline pipe = GetPipeline(*a.ps, a.vs, a.fs, vl, c, d, strip && indexed, idxFmt);
    if (!pipe) {
        *end = 6;
        return;
    }
    if (Batch() & 1) {   // (wb8) gathered: one writeBuffer per batch (FlushUpload), not per draw
        if (E.up.size() < kUpBytes)
            E.up.resize(kUpBytes);
        if (base < E.upStart + E.upLen || base + total - E.upStart > kUpBytes) {
            FlushUpload();
            E.upStart = base;
        }
        if (total > kUpBytes) {   // bigger than the batch buffer: on its own
            wgpuQueueWriteBuffer(E.queue, E.ring, base, E.stage.data(), total);
            E.upStart = base + total;
        } else {
            memcpy(E.up.data() + (base - E.upStart), E.stage.data(), total);
            E.upLen = base + total - E.upStart;
        }
    } else {
        wgpuQueueWriteBuffer(E.queue, E.ring, base, E.stage.data(), total);
        if (P.on > 0) {
            P.writes++;
            P.writeBytes += total;
        }
    }
    if (vsAt < 0) {
        vsAt = (int64_t)(base + vsOff);
        if (Batch() & 2) {
            memcpy(E.lastVs, E.stage.data() + vsOff, kVsBytes);
            E.lastVsOff = vsAt;
        }
    }
    if (psAt < 0) {
        psAt = (int64_t)(base + psOff);
        if (Batch() & 2) {
            memcpy(E.lastPs, E.stage.data() + psOff, kPsBytes);
            E.lastPsOff = psAt;
        }
    }
    // (wb9) the vertex bindings: the ring offset of each slot's data (a reused constant block, or this draw's)
    uint64_t slotAt[kMaxSlots];
    for (uint32_t s = 0; s < vl.nbuf; s++) {
        if (constAt[s] >= 0) {
            slotAt[s] = (uint64_t)constAt[s];
            continue;
        }
        slotAt[s] = base + slotOff[s];
        if (vl.buf[s].stream < 0 && (Batch() & 8)) {
            memcpy(E.lastConst, E.stage.data() + slotOff[s], sizeof E.lastConst);
            E.lastConstOff = (int64_t)slotAt[s];
        }
    }
    bool shared = vbSlot >= 0 && base == predBase;   // the stride alignment held: draw from the ring bound at 0
    uint32_t firstVertex = shared ? (uint32_t)(slotAt[vbSlot] / vl.buf[vbSlot].stride) : 0;

    // textures: a slot the shader declares as 2D / cube gets a texture of that kind, else a white one
    Tex *bound[kMaxTextures];
    Sampler *smp[kMaxTextures];
    for (uint32_t t = 0; t < kMaxTextures; t++) {
        bool wantCube = (a.fs->cubeMask >> t) & 1;
        Tex *tx = a.tex[t];
        if (!tx || tx->depth || tx == E.passColor || tx->cube != wantCube || !tx->sampled)
            tx = wantCube ? E.whiteCube : E.white2D;
        tx->usedGen = E.encGen;
        bound[t] = tx;
        smp[t] = GetSampler(a.smp[t]);
    }
    WGPUBindGroup bg = GetBindGroup(a.fs->cubeMask, bound, smp);

    WGPURenderPassEncoder p = E.pass;
    // (wb8, B3_WEBGPU_BATCH bit 4) state the pass already has is not set again (E.pc, reset when a pass begins)
    bool skip = (Batch() & 4) != 0;
    Exec::PassCache &pc = E.pc;
    if (!skip || pc.pipe != pipe) {
        wgpuRenderPassEncoderSetPipeline(p, pipe);
        pc.pipe = pipe;
    }
    uint32_t dyn[2] = {(uint32_t)vsAt, (uint32_t)psAt};
    if (!skip || pc.bg != bg || pc.dyn[0] != dyn[0] || pc.dyn[1] != dyn[1]) {
        wgpuRenderPassEncoderSetBindGroup(p, 0, bg, 2, dyn);
        pc.bg = bg;
        pc.dyn[0] = dyn[0];
        pc.dyn[1] = dyn[1];
    }
    for (uint32_t s = 0; s < vl.nbuf; s++) {
        uint64_t off = slotAt[s], sz = slotBytes[s];
        if (shared && (int)s == vbSlot) {
            off = 0;
            sz = kRingBytes;
        }
        if (!skip || pc.vbOff[s] != off || pc.vbSize[s] != sz) {
            wgpuRenderPassEncoderSetVertexBuffer(p, s, E.ring, off, sz);
            pc.vbOff[s] = off;
            pc.vbSize[s] = sz;
        }
    }
    float vp[4];
    if (a.hasViewport)
        memcpy(vp, a.viewport, sizeof vp);
    else {
        vp[0] = vp[1] = 0.0f;
        vp[2] = (float)tw;
        vp[3] = (float)th;
    }
    if (!skip || memcmp(vp, pc.vp, sizeof vp)) {
        wgpuRenderPassEncoderSetViewport(p, vp[0], vp[1], vp[2], vp[3], 0.0f, 1.0f);
        memcpy(pc.vp, vp, sizeof vp);
    }
    uint32_t sc[4] = {(uint32_t)x0, (uint32_t)y0, (uint32_t)(x1 - x0), (uint32_t)(y1 - y0)};
    if (!skip || memcmp(sc, pc.sc, sizeof sc)) {
        wgpuRenderPassEncoderSetScissorRect(p, sc[0], sc[1], sc[2], sc[3]);
        memcpy(pc.sc, sc, sizeof sc);
    }
    WGPUColor bc = {a.blend[0], a.blend[1], a.blend[2], a.blend[3]};
    if (a.ps->blendEnable &&
        (a.ps->srcBlend == BF_CONST_ALPHA || a.ps->srcBlend == BF_INV_CONST_ALPHA || a.ps->dstBlend == BF_CONST_ALPHA ||
         a.ps->dstBlend == BF_INV_CONST_ALPHA))
        bc.r = bc.g = bc.b = bc.a;   // the colour factor reads the alpha channel
    float bf[4] = {(float)bc.r, (float)bc.g, (float)bc.b, (float)bc.a};
    if (!skip || memcmp(bf, pc.blend, sizeof bf)) {
        wgpuRenderPassEncoderSetBlendConstant(p, &bc);
        memcpy(pc.blend, bf, sizeof bf);
    }
    if (!skip || pc.stencil != a.stencilRef) {
        wgpuRenderPassEncoderSetStencilReference(p, a.stencilRef);
        pc.stencil = a.stencilRef;
    }
    // an open occlusion query starts with its first draw (after the draw's set-up, inside the pass)
    if (E.openSlot >= 0 && !E.openBegun && !E.openEnded && E.qCount < kMaxQueries) {
        E.openIndex = E.qCount++;
        E.qSlot[E.openIndex] = (uint32_t)E.openSlot;
        wgpuRenderPassEncoderBeginOcclusionQuery(p, E.openIndex);
        E.openBegun = true;
    }
    if (indexed) {
        uint64_t ibOff = base + idxOff, ibSize = idxBytes;
        uint32_t firstIndex = 0;
        if (shared) {   // (wb9) the ring as the index buffer too: firstIndex instead of an offset
            firstIndex = (uint32_t)(ibOff / (index32 ? 4 : 2));
            ibOff = 0;
            ibSize = kRingBytes;
        }
        if (!skip || pc.ibOff != ibOff || pc.ibSize != ibSize || pc.ibFmt != (int)idxFmt) {
            wgpuRenderPassEncoderSetIndexBuffer(p, E.ring, idxFmt, ibOff, ibSize);
            pc.ibOff = ibOff;
            pc.ibSize = ibSize;
            pc.ibFmt = (int)idxFmt;
        }
        wgpuRenderPassEncoderDrawIndexed(p, idxCount, 1, firstIndex, a.baseVertex + (int32_t)firstVertex, 0);
    } else {
        wgpuRenderPassEncoderDraw(p, a.vertexCount, 1, firstVertex, 0);
    }
}

PipelineState PostState(ShaderRec *, ShaderRec *)
{
    PipelineState ps;
    memset(&ps, 0, sizeof ps);
    ps.topology = TOPO_TRIANGLES;
    ps.colorWriteMask = 0xF;
    ps.cull = CULL_NONE;
    ps.depthFunc = CMP_ALWAYS;
    return ps;
}

void PostArgs(DrawArgs &a, const PipelineState *ps, ShaderRec *vs, ShaderRec *fs)
{
    memset(&a, 0, sizeof a);
    a.ps = ps;
    a.vs = vs;
    a.fs = fs;
    for (int t = 0; t < kMaxTextures; t++) {
        a.smp[t].minFilter = a.smp[t].magFilter = FILTER_LINEAR;
        a.smp[t].u = a.smp[t].v = a.smp[t].w = ADDR_CLAMP;
    }
    a.scissor = {0, 0, 1 << 20, 1 << 20};
}

// A full-screen pass of `fs` reading `src` into `dst`
void PostPass(ShaderRec *fs, Tex *src, Tex *dst, const float *p0)
{
    PipelineState ps = PostState(NULL, NULL);
    DrawArgs a;
    PostArgs(a, &ps, E.postVS, fs);
    float consts[8] = {p0[0], p0[1], p0[2], p0[3], 0, 0, 0, 0};
    a.psConst = (const uint8_t *)consts;
    a.psBytes = sizeof consts;
    a.tex[0] = src;
    a.vertexCount = 3;
    SetCur(dst, NULL);
    DoDraw(a);
}

// Clear (rectangle): the pending clear (a whole target with no draw yet), else a triangle in a scissor
void DoClear(const ClearPayload &c)
{
    Tex *col = E.cur[0], *dep = E.cur[1];
    if (!col && !dep)
        return;
    bool wantColor = (c.flags & CLEAR_COLOR) && col;
    bool wantDepth = (c.flags & CLEAR_DEPTH) && dep;
    bool wantStencil = (c.flags & CLEAR_STENCIL) && dep && dep->stencil;
    if (!wantColor && !wantDepth && !wantStencil)
        return;
    if (c.full && !E.pass && !(PassFix() & 4)) {   // PASSFIX bit 4: whole-target clears drawn like partial ones
        if (!E.pendAny)
            memset(&E.pend, 0, sizeof E.pend);
        if (wantColor) {
            E.pend.color = true;
            E.pend.rgba[0] = ((c.argb >> 16) & 0xFF) / 255.0;
            E.pend.rgba[1] = ((c.argb >> 8) & 0xFF) / 255.0;
            E.pend.rgba[2] = (c.argb & 0xFF) / 255.0;
            E.pend.rgba[3] = (c.argb >> 24) / 255.0;
        }
        if (wantDepth) {
            E.pend.depth = true;
            E.pend.depthValue = c.depth;
        }
        if (wantStencil) {
            E.pend.stencil = true;
            E.pend.stencilValue = c.stencil & 0xFF;
        }
        E.pendAny = true;
        return;
    }
    PipelineState ps;
    memset(&ps, 0, sizeof ps);
    ps.topology = TOPO_TRIANGLES;
    ps.colorWriteMask = wantColor ? 0xF : 0;
    ps.depthTest = 1;
    ps.depthWrite = wantDepth;
    ps.depthFunc = CMP_ALWAYS;
    ps.stencilEnable = wantStencil;
    ps.stencilFunc = CMP_ALWAYS;
    ps.stencilFail = ps.stencilDepthFail = ps.stencilPass = SO_REPLACE;
    ps.stencilReadMask = ps.stencilWriteMask = 0xFF;
    ps.cull = CULL_NONE;
    DrawArgs a;
    PostArgs(a, &ps, E.postVS, E.clearPS[(wantColor ? 1 : 0) | (wantDepth ? 2 : 0)]);
    float consts[8] = {((c.argb >> 16) & 0xFF) / 255.0f, ((c.argb >> 8) & 0xFF) / 255.0f, (c.argb & 0xFF) / 255.0f,
                       (c.argb >> 24) / 255.0f, c.depth, 0, 0, 0};
    a.psConst = (const uint8_t *)consts;
    a.psBytes = sizeof consts;
    a.vertexCount = 3;
    a.scissor = c.rect;
    a.stencilRef = c.stencil & 0xFF;
    DoDraw(a);
}

// ---- the performance overlay's glyphs (the Vulkan overlay's, vk_backend.cpp DrawOverlay) ----
struct Glyph { char c; uint8_t rows[7]; };
const Glyph kGlyphs[] = {
    {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}}, {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}}, {'3', {0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E}},
    {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}}, {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
    {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}}, {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
    {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}}, {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
    {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}}, {':', {0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00}},
    {'/', {0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10}}, {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
    {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}}, {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
    {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}}, {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}},
    {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}}, {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11}}, {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}}, {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}},
};

// The overlay's text in the top-right corner of `dst` (w x h): each glyph pixel a small quad, as vk_backend.cpp
void DrawOverlay(Tex *dst, uint32_t w, uint32_t h, const char *text)
{
    struct V { float x, y; uint32_t c; };
    std::vector<V> v;
    float px = floorf((float)h / 360.0f + 0.5f);
    if (px < 1.0f) px = 1.0f;
    size_t n = strlen(text);
    const uint32_t kPlate = 0x50000000u, kShadow = 0x90000000u, kFigure = 0xE0DCE0E4u, kUnit = 0xD0939AA3u;
    float textW = ((float)n * 6.0f - 1.0f) * px;
    float pad = px;
    float plateH = 7.0f * px + 2.0f * pad;
    float top = floorf(((float)h / 30.0f - plateH) * 0.5f);
    if (top < 1.0f) top = 1.0f;
    float x0 = (float)w - (top + 2.0f * px) - pad - textW, y0 = top + pad;
    auto quad = [&](float ax, float ay, float bx, float by, uint32_t c) {
        float l = ax / (float)w * 2.0f - 1.0f, r = bx / (float)w * 2.0f - 1.0f;
        float t = ay / (float)h * 2.0f - 1.0f, b = by / (float)h * 2.0f - 1.0f;
        V q[6] = {{l, t, c}, {r, t, c}, {r, b, c}, {l, t, c}, {r, b, c}, {l, b, c}};
        v.insert(v.end(), q, q + 6);
    };
    quad(x0 - pad, y0 - pad, x0 + textW + pad, y0 + 7.0f * px + pad, kPlate);
    for (int pass = 0; pass < 2; pass++) {
        float off = pass ? 0.0f : px;
        for (size_t i = 0; i < n; i++) {
            char ch = text[i] >= 'a' && text[i] <= 'z' ? (char)(text[i] - 32) : text[i];
            const Glyph *g = NULL;
            for (const Glyph &k : kGlyphs)
                if (k.c == ch)
                    g = &k;
            if (!g)
                continue;
            bool figure = (ch >= '0' && ch <= '9') || ch == '.' || ch == '-';
            uint32_t col = pass ? (figure ? kFigure : kUnit) : kShadow;
            for (int r = 0; r < 7; r++)
                for (int c = 0; c < 5; c++)
                    if (g->rows[r] & (0x10 >> c)) {
                        float gx = x0 + ((float)i * 6.0f + (float)c) * px + off, gy = y0 + (float)r * px + off;
                        quad(gx, gy, gx + px, gy + px, col);
                    }
        }
    }
    PipelineState ps = PostState(NULL, NULL);
    ps.blendEnable = 1;
    ps.srcBlend = BF_SRC_ALPHA;
    ps.dstBlend = BF_INV_SRC_ALPHA;
    ps.blendOp = BO_ADD;
    ps.streamStride[0] = sizeof(V);
    ps.attributes[0].stream = 0; ps.attributes[0].format = VF_FLOAT2; ps.attributes[0].offset = 0;
    ps.attributes[1].stream = 0; ps.attributes[1].format = VF_BGRA8_UNORM; ps.attributes[1].offset = 8;
    DrawArgs a;
    PostArgs(a, &ps, E.overlayVS, E.overlayPS);
    a.streams[0] = (const uint8_t *)v.data();
    a.streamBytes[0] = (uint32_t)(v.size() * sizeof(V));
    a.vertexCount = (uint32_t)v.size();
    SetCur(dst, NULL);
    DoDraw(a);
}

Tex *PostTarget(int i, uint32_t w, uint32_t h)
{
    Tex *t = E.post[i];
    if (t && t->desc.width == w && t->desc.height == h)
        return t;
    if (t) {
        if (E.cur[0] == t)
            SetCur(NULL, NULL);
        Retire(t);
    }
    return E.post[i] = MakeInternal(w, h, FMT_BGRA8, TEX_SAMPLED | TEX_RENDER_TARGET);
}

// The picture to show: the back buffer, or the chain's last image; *w / *h = its size (vk_backend.cpp RunPostChain)
Tex *RunPostChain(Tex *bb, bool fxaa, float sharpen, int k, const char *overlayText, uint32_t *w, uint32_t *h)
{
    *w = bb->desc.width;
    *h = bb->desc.height;
    bool overlay = overlayText && *overlayText;
    if (k < 1)
        k = 1;
    if (k <= 1 && !fxaa && sharpen <= 0.0f && !overlay)
        return bb;
    uint32_t bw = *w, bh = *h;
    uint32_t pw = k > 1 ? (bw + (uint32_t)k / 2) / (uint32_t)k : bw, ph = k > 1 ? (bh + (uint32_t)k / 2) / (uint32_t)k : bh;
    Tex *src = bb;
    int next = 0;
    auto dst = [&]() { Tex *t = PostTarget(next, pw, ph); next ^= 1; return t; };
    if (k > 1 || (!fxaa && sharpen <= 0.0f)) {
        float p[4] = {(float)k, (float)bw - 1.0f, (float)bh - 1.0f, 0.0f};
        Tex *t = dst();
        PostPass(E.resolvePS, src, t, p);
        src = t;
    }
    if (fxaa) {
        float p[4] = {1.0f / (float)pw, 1.0f / (float)ph, 0.0f, 0.0f};
        Tex *t = dst();
        PostPass(E.fxaaPS, src, t, p);
        src = t;
    }
    if (sharpen > 0.0f) {
        float p[4] = {sharpen > 1.0f ? 1.0f : sharpen, (float)pw - 1.0f, (float)ph - 1.0f, 0.0f};
        Tex *t = dst();
        PostPass(E.casPS, src, t, p);
        src = t;
    }
    if (overlay)
        DrawOverlay(src, pw, ph, overlayText);
    *w = pw;
    *h = ph;
    return src;
}

// Draws `pic` aspect-correct (DisplayAspect) into the middle of `dst` (the rest black) with a linear filter
void BlitFitted(Tex *pic, Tex *dst, float aspect)
{
    uint32_t sw = dst->desc.width, sh = dst->desc.height;
    if (aspect <= 0.0f)
        aspect = 4.0f / 3.0f;
    uint32_t dw = sw, dh = (uint32_t)((float)sw / aspect + 0.5f);
    if (dh > sh) {
        dh = sh;
        dw = (uint32_t)((float)sh * aspect + 0.5f);
    }
    int32_t dx = (int32_t)(sw - dw) / 2, dy = (int32_t)(sh - dh) / 2;
    SetCur(dst, NULL);
    memset(&E.pend, 0, sizeof E.pend);
    E.pend.color = true;
    E.pend.rgba[0] = E.pend.rgba[1] = E.pend.rgba[2] = 0.0;
    E.pend.rgba[3] = 1.0;
    E.pend.depth = E.pend.stencil = false;
    E.pendAny = true;
    PipelineState ps = PostState(NULL, NULL);
    DrawArgs a;
    PostArgs(a, &ps, E.postVS, E.blitPS);
    a.tex[0] = pic;
    a.vertexCount = 3;
    a.hasViewport = true;
    a.viewport[0] = (float)dx;
    a.viewport[1] = (float)dy;
    a.viewport[2] = (float)dw;
    a.viewport[3] = (float)dh;
    DoDraw(a);
}

// ---- read-backs ----
struct ReadJob {
    WGPUBuffer buffer;
    uint32_t w, h, pitch;
    void *dest;
    std::atomic<int> *done;
    bool swap;
};

void OnReadMapped(WGPUMapAsyncStatus status, WGPUStringView message, void *u1, void *)
{
    (void)message;
    ReadJob *j = (ReadJob *)u1;
    int result = -1;
    if (status == WGPUMapAsyncStatus_Success) {
        const uint8_t *p = (const uint8_t *)wgpuBufferGetConstMappedRange(j->buffer, 0, (size_t)j->pitch * j->h);
        if (p) {
            for (uint32_t y = 0; y < j->h; y++)
                memcpy((uint8_t *)j->dest + (size_t)y * j->w * 4, p + (size_t)y * j->pitch, (size_t)j->w * 4);
            if (j->swap)   // B3_WEBGPU_RGBA: the game reads BGRA
                SwapRB((uint8_t *)j->dest, (size_t)j->w * 4 * j->h);
            result = 1;
        }
        wgpuBufferUnmap(j->buffer);
    }
    if (TestFree() & 8)
        wgpuBufferDestroy(j->buffer);
    if (!(TestFree() & 4))
        wgpuBufferRelease(j->buffer);
    j->done->store(result, std::memory_order_release);
    delete j;
}

// Copies the BGRA8 colour texture into the game thread's buffer (asynchronously: the map callback fills it)
void ReadTexture(Tex *t, uint32_t w, uint32_t h, void *dest, std::atomic<int> *done)
{
    if (!t || t->desc.format != FMT_BGRA8 || t->decode || t->desc.width != w || t->desc.height != h) {
        done->store(-1, std::memory_order_release);
        return;
    }
    FlushPending();
    EndPass();
    EnsureEncoder();
    ReadJob *j = new ReadJob();
    j->w = w;
    j->h = h;
    j->pitch = AlignUp(w * 4, 256);
    j->dest = dest;
    j->done = done;
    j->swap = t->fmt == WGPUTextureFormat_RGBA8Unorm;
    WGPUBufferDescriptor bd = WGPU_BUFFER_DESCRIPTOR_INIT;
    bd.usage = WGPUBufferUsage_MapRead | WGPUBufferUsage_CopyDst;
    bd.size = (uint64_t)j->pitch * h;
    j->buffer = wgpuDeviceCreateBuffer(E.device, &bd);
    WGPUTexelCopyTextureInfo src = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT;
    src.texture = t->tex;
    WGPUTexelCopyBufferInfo dst = WGPU_TEXEL_COPY_BUFFER_INFO_INIT;
    dst.buffer = j->buffer;
    dst.layout.bytesPerRow = j->pitch;
    dst.layout.rowsPerImage = h;
    WGPUExtent3D ext = {w, h, 1};
    wgpuCommandEncoderCopyTextureToBuffer(E.enc, &src, &dst, &ext);
    t->usedGen = E.encGen;
    Submit();
    if (EnvInt("B3_WEBGPU_TESTREADMODE") & 1) {   // diagnostic: the copy without the map
        wgpuBufferRelease(j->buffer);
        done->store(-1, std::memory_order_release);
        delete j;
        return;
    }
    WGPUBufferMapCallbackInfo ci = WGPU_BUFFER_MAP_CALLBACK_INFO_INIT;
    ci.mode = WGPUCallbackMode_AllowSpontaneous;
    ci.callback = OnReadMapped;
    ci.userdata1 = j;
    wgpuBufferMapAsync(j->buffer, WGPUMapMode_Read, 0, bd.size, ci);
}

// ---- surface ----
bool ConfigureSurface(uint32_t w, uint32_t h)
{
    if (!E.surface || !w || !h)
        return false;
    WGPUSurfaceConfiguration c = WGPU_SURFACE_CONFIGURATION_INIT;
    c.device = E.device;
    c.format = E.surfaceFormat;
    c.usage = WGPUTextureUsage_RenderAttachment;
    c.width = w;
    c.height = h;
    c.alphaMode = WGPUCompositeAlphaMode_Opaque;
    c.presentMode = WGPUPresentMode_Fifo;
    wgpuSurfaceConfigure(E.surface, &c);
    E.cfgW = w;
    E.cfgH = h;
    return true;
}

// GPU back-pressure: Present asks the queue when its work is done and Tick runs no further frame while more than
// $B3_WEBGPU_INFLIGHT (default 3 since wb8, 2 before; 0 = off) presented frames are still on the GPU. Without it, a browser whose GPU process
// falls behind (Firefox on macOS, 2026-12-02: frames submitted at 60/s with valid surface textures, nothing shown)
// queues frames without bound.
// (wb9) $B3_WEBGPU_POKE: while presented frames are on the GPU, an empty queue submit every ~1 ms (a timer from
// Atomics.waitAsync's timeout, which, unlike setTimeout, is not clamped to 4 ms). Firefox's GPU process looks for
// finished work and runs the completion callbacks (onSubmittedWorkDone, mapAsync) when it handles a submit or its own
// poll timer: without a submit, a frame's "done" arrives up to a poll period after the GPU finished. nfsu2.xyz does
// the same for Firefox ("poke"). Default: on in Firefox, off elsewhere; 0 / 1 force it.
EM_JS(int, b3_wgpu_is_firefox, (), { return navigator.userAgent.indexOf('Firefox') >= 0 ? 1 : 0; });
int PokeMode()
{
    static int v = -1;
    if (v < 0) {
        const char *e = getenv("B3_WEBGPU_POKE");
        v = e && *e ? atoi(e) : b3_wgpu_is_firefox();
    }
    return v;
}
uint32_t g_presentsSubmitted, g_presentsDone, g_backlogMax;
bool g_poking;
uint32_t g_pokes;
int32_t g_pokeWord;
void PokeStep(int32_t *, uint32_t, ATOMICS_WAIT_RESULT_T, void *)
{
    if (!E.running || g_presentsSubmitted == g_presentsDone || E.sh->state.load(std::memory_order_relaxed) < 0) {
        g_poking = false;
        return;
    }
    wgpuQueueSubmit(E.queue, 0, NULL);
    g_pokes++;
    ATOMICS_WAIT_TOKEN_T tok = emscripten_atomic_wait_async((volatile void *)&g_pokeWord, 0, PokeStep, NULL, 1.0);
    if (!EMSCRIPTEN_IS_VALID_WAIT_TOKEN(tok))
        g_poking = false;
}
void StartPoke()
{
    if (!PokeMode() || g_poking)
        return;
    g_poking = true;
    ATOMICS_WAIT_TOKEN_T tok = emscripten_atomic_wait_async((volatile void *)&g_pokeWord, 0, PokeStep, NULL, 1.0);
    if (!EMSCRIPTEN_IS_VALID_WAIT_TOKEN(tok))
        g_poking = false;
}

void OnPresentWorkDone(WGPUQueueWorkDoneStatus, WGPUStringView, void *, void *)
{
    if (P.on > 0) {
        double lat = Now() - P.submitAt[g_presentsDone % 64];
        P.gpuLatSum += lat;
        P.gpuLatN++;
        if (lat > P.gpuLatMax)
            P.gpuLatMax = lat;
    }
    g_presentsDone++;
}

// (wb8) one present's accounting and, every kProfWindow presents, the "prof rt" / "prof iv" lines
// The interval is divided by the frame's vertical blanks (the game's 30 Hz scenes present every second blank on
// purpose, natively too): "prof iv" and the fps figures are per 60 Hz blank; "30hz" counts those frames.
void ProfPresent(uint32_t blanks)
{
    double now = Now();
    P.frameExec += now - P.tickStart;   // this Tick's share up to the present
    P.tickStart = now;
    if (blanks < 1)
        blanks = 1;
    P.frameNo++;
    if (P.lastPresent > 0) {
        P.iv.push_back((float)((now - P.lastPresent) / blanks));
        P.exec.push_back((float)P.frameExec);
        if (blanks > 1)
            P.twoBlank++;
        if (P.lastPresentRaf > 0) {
            double dv = (P.tickRaf - P.lastPresentRaf) / blanks;
            P.dv.push_back((float)dv);
            if (dv > 25.0)
                Log("prof hitch: frame %u delivered %.1f ms after the last (blanks %u) | exec %.2f ms | pipes %u "
                    "(%.1f ms, async %u, not ready %u) | textures %u (%.1f ms) | uploads %u (%.0f KB) | skipped by "
                    "in-flight %u | gpu lat %.1f",
                    P.frameNo, dv * blanks, blanks, P.frameExec, P.fr.pipes, P.fr.pipeMs, P.fr.pipesAsync, P.fr.missing,
                    P.fr.texCreated, P.fr.texMs, P.fr.uploads, P.fr.uploadKB, P.fr.skips,
                    P.gpuLatN ? P.gpuLatSum / P.gpuLatN : 0.0);
        }
    }
    memset(&P.fr, 0, sizeof P.fr);
    P.lastPresent = now;
    P.lastPresentRaf = P.tickRaf;
    P.frameExec = 0;
    if (P.iv.size() < kProfWindow)
        return;
    std::vector<float> s = P.iv;
    std::sort(s.begin(), s.end());
    double sum = 0, esum = 0, emax = 0;
    for (float v : P.iv) sum += v;
    for (float v : P.exec) { esum += v; if (v > emax) emax = v; }
    std::vector<float> es = P.exec;
    std::sort(es.begin(), es.end());
    size_t n = s.size();
    float p99 = s[(size_t)(n * 0.99) < n ? (size_t)(n * 0.99) : n - 1];
    Log("prof rt: fps %.1f p1 %.1f min %.1f | exec ms avg %.2f p99 %.2f max %.2f | draw ms %.2f | draws %.0f writes %.0f "
        "%.0f KB submits %.1f | new pipes %u (%.1f ms) bgs %u (%.1f ms) | gpu lat avg %.1f max %.1f | skip inflight %u "
        "starved %u idle %u ticks %u | raf avg %.2f max %.2f | 30hz %u",
        1000.0 * n / sum, 1000.0 / p99, 1000.0 / s[n - 1], esum / n, es[(size_t)(n * 0.99) < n ? (size_t)(n * 0.99) : n - 1],
        emax, P.drawMs / n, (double)P.draws / n, (double)P.writes / n, P.writeBytes / n / 1024.0, (double)P.submits / n,
        P.pipes, P.pipeMs, P.bgs, P.bgMs, P.gpuLatN ? P.gpuLatSum / P.gpuLatN : 0.0, P.gpuLatMax, P.skipInflight, P.starved,
        P.ticksIdle, P.ticks, P.ticks ? P.rafSum / P.ticks : 0.0, P.rafMax, P.twoBlank);
    {   // (wb9) the delivered intervals and the present tick
        std::vector<float> d = P.dv, t = P.ptick;
        std::sort(d.begin(), d.end());
        std::sort(t.begin(), t.end());
        double dsum = 0, tsum = 0;
        for (float v : d) dsum += v;
        for (float v : t) tsum += v;
        size_t dn = d.size(), tn = t.size();
        Log("prof dv: fps %.1f p1 %.1f min %.1f | ptick ms avg %.2f p99 %.2f max %.2f | early ms %.2f runs %u | "
            "pipes async %u (%.1f ms) not ready %u warm %u loaded %u | pokes %u",
            dn ? 1000.0 * dn / dsum : 0.0, dn ? 1000.0 / d[(size_t)(dn * 0.99) < dn ? (size_t)(dn * 0.99) : dn - 1] : 0.0,
            dn ? 1000.0 / d[dn - 1] : 0.0, tn ? tsum / tn : 0.0,
            tn ? t[(size_t)(tn * 0.99) < tn ? (size_t)(tn * 0.99) : tn - 1] : 0.0, tn ? t[tn - 1] : 0.0, P.earlyMs / n,
            P.earlyRuns, P.pipesAsync, P.asyncPipeMs, P.pipesMissing, P.pipesWarm, P.warmLoaded, g_pokes);
        g_pokes = 0;
    }
    char line[1400];
    int k = snprintf(line, sizeof line, "prof iv:");
    for (size_t i = 0; i < n && k < (int)sizeof line - 8; i++)
        k += snprintf(line + k, sizeof line - k, " %d", (int)(P.iv[i] * 10.0f + 0.5f));
    fprintf(stderr, "deburn3: webgpu: %s\n", line);
    k = snprintf(line, sizeof line, "prof dl:");
    for (size_t i = 0; i < P.dv.size() && k < (int)sizeof line - 8; i++)
        k += snprintf(line + k, sizeof line - k, " %d", (int)(P.dv[i] * 10.0f + 0.5f));
    fprintf(stderr, "deburn3: webgpu: %s\n", line);
    P.dv.clear();
    P.ptick.clear();
    P.earlyMs = P.asyncPipeMs = 0;
    P.earlyRuns = P.pipesAsync = P.pipesMissing = P.pipesWarm = 0;
    P.iv.clear();
    P.exec.clear();
    P.draws = P.writes = P.submits = P.pipes = P.bgs = P.skipInflight = P.starved = P.ticks = P.ticksIdle = P.twoBlank = 0;
    P.writeBytes = P.pipeMs = P.bgMs = P.rafSum = P.rafMax = P.gpuLatSum = P.gpuLatMax = P.drawMs = 0;
    P.gpuLatN = 0;
}
int InFlightLimit()
{
    static int lim = -1;
    if (lim < 0) {
        const char *e = getenv("B3_WEBGPU_INFLIGHT");
        lim = e && *e ? atoi(e) : 3;   // (wb8) 3: Firefox reports a present's work done ~21 ms after its submit even
                                       // when it keeps up (a pipeline delay): with 2 a 60 Hz frame often waited for it
    }
    return lim;
}

// (wb7) $B3_WEBGPU_KEEPALIVE=1 (off by default): every animation frame presents. An animation frame in which the game
// delivers no frame (a read-back, a loading pause, the back-pressure above) presents the last picture again from
// lastOut. Written while testing the theory that Firefox stops showing a canvas that skips animation frames; it did
// not (the Firefox freeze was a garbage-collected OffscreenCanvas: docs/research/pc-port-web.md "Firefox freeze").
int KeepAlive()
{
    static int v = -1;
    if (v < 0) {
        const char *e = getenv("B3_WEBGPU_KEEPALIVE");
        v = e && *e ? atoi(e) : 0;
        if (e && *e)
            Log("B3_WEBGPU_KEEPALIVE=%d", v);
    }
    return v;
}

void KeepAlivePresent()
{
    Tex *lo = E.lastOut;
    if (!lo)
        return;
    WGPUSurfaceTexture st = WGPU_SURFACE_TEXTURE_INIT;
    wgpuSurfaceGetCurrentTexture(E.surface, &st);
    bool surfOk = st.texture && (st.status == WGPUSurfaceGetCurrentTextureStatus_SuccessOptimal ||
                                 st.status == WGPUSurfaceGetCurrentTextureStatus_SuccessSuboptimal);
    if (surfOk) {
        Tex *save[2] = {E.cur[0], E.cur[1]};
        FlushPending();
        EndPass();
        Tex surf;
        memset(&surf, 0, sizeof surf);
        surf.uid = ++E.nextUid;
        surf.tex = st.texture;
        surf.fmt = E.surfaceFormat;
        surf.desc.width = wgpuTextureGetWidth(st.texture);
        surf.desc.height = wgpuTextureGetHeight(st.texture);
        surf.desc.levels = 1;
        surf.desc.format = FMT_BGRA8;
        surf.desc.flags = TEX_RENDER_TARGET | TEX_NOSCALE;
        surf.base = surf.desc;
        WGPUTextureViewDescriptor vd = WGPU_TEXTURE_VIEW_DESCRIPTOR_INIT;
        surf.attach = wgpuTextureCreateView(st.texture, &vd);
        BlitFitted(lo, &surf, (float)lo->desc.width / (float)lo->desc.height);
        SetCur(NULL, NULL);
        EndPass();
        Submit();
        wgpuTextureViewRelease(surf.attach);
        E.cur[0] = save[0];
        E.cur[1] = save[1];
    }
    if (st.texture)
        wgpuTextureRelease(st.texture);
}

void DoPresent(const PresentPayload &p)
{
    FlushPending();
    EndPass();
    Tex *bb = GetTex(p.backBuffer);
    E.backBufferHandle = p.backBuffer;
    Tex *save[2] = {E.cur[0], E.cur[1]};
    uint32_t reqW = E.sh->outW.load(std::memory_order_relaxed), reqH = E.sh->outH.load(std::memory_order_relaxed);
    if (reqW && reqH && (reqW != E.cfgW || reqH != E.cfgH))
        ConfigureSurface(reqW, reqH);
    else if (int n = EnvInt("B3_WEBGPU_RECONFIG")) {   // (wb7 experiment) configure the surface again every n presents
        static uint32_t k;
        if (++k % (uint32_t)n == 0)
            ConfigureSurface(E.cfgW, E.cfgH);
    }
    if (bb && getenv("B3_WEBGPU_TESTCLEAR") && atoi(getenv("B3_WEBGPU_TESTCLEAR")) == 3) {
        // diagnostic 3: the game's back buffer is cleared to magenta before the post chain / blit (does the picture path
        // carry a colour at all?)
        SetCur(bb, NULL);
        E.pendAny = true;
        memset(&E.pend, 0, sizeof E.pend);
        E.pend.color = true;
        E.pend.rgba[0] = E.pend.rgba[2] = E.pend.rgba[3] = 1.0f;
        FlushPending();
        SetCur(NULL, NULL);
    }
    if (bb) {
        uint32_t pw, ph;
        Tex *pic = RunPostChain(bb, p.fxaa != 0, p.sharpen, (int)p.ssaa, p.overlay, &pw, &ph);
        WGPUSurfaceTexture st = WGPU_SURFACE_TEXTURE_INIT;
        wgpuSurfaceGetCurrentTexture(E.surface, &st);
        bool surfOk = st.texture && (st.status == WGPUSurfaceGetCurrentTextureStatus_SuccessOptimal ||
                                     st.status == WGPUSurfaceGetCurrentTextureStatus_SuccessSuboptimal);
        {   // presentation health in the page log: a count every 1800 presents, every change of the surface status
            static uint32_t presents, failed, lastStatus = WGPUSurfaceGetCurrentTextureStatus_SuccessOptimal;
            presents++;
            if (!surfOk)
                failed++;
            if ((uint32_t)st.status != lastStatus) {
                Log("surface: getCurrentTexture status %u -> %u at present %u (texture %p, canvas %ux%u, configured %ux%u)",
                    lastStatus, (uint32_t)st.status, presents, (void *)st.texture, reqW, reqH, E.cfgW, E.cfgH);
                lastStatus = (uint32_t)st.status;
            }
            if (presents % 1800 == 0) {
                Log("surface: %u presents, %u without a surface texture; GPU backlog now %u, max %u (limit %d)",
                    presents, failed, g_presentsSubmitted - g_presentsDone, g_backlogMax, InFlightLimit());
                g_backlogMax = 0;
            }
            if (!surfOk)
                E.cfgW = E.cfgH = 0;   // outdated / lost / timeout: configure the surface again next frame
        }
        if (surfOk) {
            Tex surf;
            memset(&surf, 0, sizeof surf);
            surf.uid = ++E.nextUid;
            surf.tex = st.texture;
            surf.fmt = E.surfaceFormat;
            surf.desc.width = wgpuTextureGetWidth(st.texture);
            surf.desc.height = wgpuTextureGetHeight(st.texture);
            surf.desc.levels = 1;
            surf.desc.format = FMT_BGRA8;
            surf.desc.flags = TEX_RENDER_TARGET | TEX_NOSCALE;
            surf.base = surf.desc;
            WGPUTextureViewDescriptor vd = WGPU_TEXTURE_VIEW_DESCRIPTOR_INIT;
            surf.attach = wgpuTextureCreateView(st.texture, &vd);
            E.sh->outW.store(surf.desc.width, std::memory_order_relaxed);
            E.sh->outH.store(surf.desc.height, std::memory_order_relaxed);
            static int testClear = -1;   // $B3_WEBGPU_TESTCLEAR=1: the window shows a solid colour (red, green, blue, each
            if (testClear < 0) {         // second) and no game picture: tells the presentation path from the content
                const char *e = getenv("B3_WEBGPU_TESTCLEAR");
                testClear = e && *e ? atoi(e) : 0;
            }
            if (testClear == 1) {
                static uint32_t n;
                int c = (int)((n++ / 60) % 3);
                SetCur(&surf, NULL);
                E.pendAny = true;
                E.pend.color = true;
                E.pend.depth = E.pend.stencil = false;
                E.pend.rgba[0] = c == 0 ? 1.0f : 0.0f;
                E.pend.rgba[1] = c == 1 ? 1.0f : 0.0f;
                E.pend.rgba[2] = c == 2 ? 1.0f : 0.0f;
                E.pend.rgba[3] = 1.0f;
                FlushPending();
            } else {
                BlitFitted(pic, &surf, p.aspect);
                if (KeepAlive()) {   // the same picture into lastOut: what an animation frame without a game frame shows
                    Tex *lo = E.lastOut;
                    if (!lo || lo->desc.width != surf.desc.width || lo->desc.height != surf.desc.height) {
                        if (lo) {
                            if (E.cur[0] == lo) SetCur(NULL, NULL);
                            Retire(lo);
                        }
                        lo = E.lastOut = MakeInternal(surf.desc.width, surf.desc.height, FMT_BGRA8,
                                                      TEX_SAMPLED | TEX_RENDER_TARGET);
                    }
                    if (lo)
                        BlitFitted(pic, lo, p.aspect);
                }
            }
            E.presentedThisTick = true;
            SetCur(NULL, NULL);
            EndPass();
            Submit();   // the canvas is presented when this task ends
            wgpuTextureViewRelease(surf.attach);
        } else {
            SetCur(NULL, NULL);
            EndPass();
            Submit();
        }
        if (st.texture)
            wgpuTextureRelease(st.texture);
    } else {
        Submit();
    }
    E.cur[0] = save[0];
    E.cur[1] = save[1];
    {
        WGPUQueueWorkDoneCallbackInfo ci = WGPU_QUEUE_WORK_DONE_CALLBACK_INFO_INIT;
        ci.mode = WGPUCallbackMode_AllowSpontaneous;
        ci.callback = OnPresentWorkDone;
        if (P.on > 0)
            P.submitAt[g_presentsSubmitted % 64] = Now();
        wgpuQueueOnSubmittedWorkDone(E.queue, ci);
        g_presentsSubmitted++;
        uint32_t backlog = g_presentsSubmitted - g_presentsDone;
        if (backlog > g_backlogMax)
            g_backlogMax = backlog;
        StartPoke();
    }
    E.sh->framesDone.fetch_add(1, std::memory_order_release);
    emscripten_futex_wake((volatile void *)&E.sh->framesDone, 0x7FFFFFFF);   // the game thread waits for this
    if (P.on > 0)
        ProfPresent(p.blanks);
    SaveWarm();   // (wb9) the pipeline list, when it grew and 4 s passed since its last new pipeline
}

// ---- (wb8) present cadence: one game frame per limiter period (PresentPayload::hz; times its blanks) ----
// The game's frame limiter is off while this paces (port/xd3d/device.cpp); a present is executed in the first animation
// frame that is at most half an animation frame before its time. Displays near the rate (57-63 Hz for 59.94) present
// every animation frame (each present is timed from the last one, so a display a little faster or slower than the
// rate never drops or repeats a frame: the game follows the display, as natively with VSync); faster displays (120,
// 144, 180 Hz) keep an absolute schedule that averages the rate exactly. hz 0 = not paced: every present at once.
struct Cadence {
    double sched;      // when the last present was due (absolute schedule)
    double last;       // when the last present was executed
    double rafEma;     // the animation frame interval (moving average)
    double lastRaf;
} C;

void CadenceTick(double now)
{
    if (C.lastRaf > 0) {
        double d = now - C.lastRaf;
        if (d > 0.5 && d < 100.0)
            C.rafEma = C.rafEma > 0 ? C.rafEma * 0.95 + d * 0.05 : d;
    }
    C.lastRaf = now;
}

// (wb9, $B3_WEB_LOCK, default 1) also locked when the display runs at a whole multiple of the rate (120, 180, 240 Hz
// for 59.94: k animation frames per game frame, timed from the last present as at 60 Hz). Before (0 = wb8), those
// displays kept the absolute 59.94 Hz schedule, which on a 180 Hz display lets one animation frame in ~540 slip: a
// 22.2 ms frame every ~6 s (half of wb8's late frames in Firefox, most of Chrome's). The game then runs at the
// display's 60.00 Hz, as it does natively with VSync on a 60 Hz display; 144 Hz is no multiple and keeps the schedule.
int LockMode()
{
    static int v = -1;
    if (v < 0)
        v = getenv("B3_WEB_LOCK") && *getenv("B3_WEB_LOCK") ? atoi(getenv("B3_WEB_LOCK")) : 1;
    return v;
}

bool CadenceLock(float hz)
{
    double target = 1000.0 / hz;
    int maxK = LockMode() ? 4 : 1;
    for (int k = 1; k <= maxK; k++)
        if (C.rafEma * k > target * 0.94 && C.rafEma * k < target * 1.06)
            return true;
    return false;
}

bool PresentDue(const PresentPayload &pp, double now)
{
    if (!(pp.hz > 0.0f) || C.last <= 0)
        return true;
    double period = 1000.0 / pp.hz * (pp.blanks ? pp.blanks : 1);
    double raf = C.rafEma > 0 ? C.rafEma : 1000.0 / 60.0;
    double slack = raf * 0.5;
    double due = CadenceLock(pp.hz) ? C.last + period : C.sched + period;
    return now >= due - slack;
}

void PresentDone(const PresentPayload &pp, double now)
{
    if (pp.hz > 0.0f && C.last > 0) {
        double period = 1000.0 / pp.hz * (pp.blanks ? pp.blanks : 1);
        double due = C.sched + period;
        C.sched = CadenceLock(pp.hz) || now - due > period ? now : due;   // more than a period late: start again
    } else {
        C.sched = now;
    }
    C.last = now;
}

void DoRead(const ReadPayload &r)
{
    Tex *save[2] = {E.cur[0], E.cur[1]};
    if (r.kind == READ_BACKBUFFER || r.kind == READ_TEXTURE) {
        ReadTexture(GetTex(r.handle), r.width, r.height, r.dest, r.done);
        return;
    }
    // READ_OUTPUT: the window's picture as Present composes it
    Tex *bb = GetTex(r.handle);
    if (!bb) {
        r.done->store(-1, std::memory_order_release);
        return;
    }
    FlushPending();
    EndPass();
    uint32_t pw, ph;
    Tex *pic = RunPostChain(bb, r.fxaa != 0, r.sharpen, (int)r.ssaa, r.overlay, &pw, &ph);
    Tex *out = MakeInternal(r.width, r.height, FMT_BGRA8, TEX_SAMPLED | TEX_RENDER_TARGET);
    if (!out) {
        r.done->store(-1, std::memory_order_release);
        return;
    }
    BlitFitted(pic, out, r.aspect);
    SetCur(NULL, NULL);
    EndPass();
    ReadTexture(out, r.width, r.height, r.dest, r.done);
    Retire(out);
    E.cur[0] = save[0];
    E.cur[1] = save[1];
}

// ---- commands ----
void DoCreateTexture(const CreateTexturePayload &c)
{
    if (c.handle >= E.tex.size())
        E.tex.resize(c.handle + 1, NULL);
    if (E.tex[c.handle]) {   // re-created under the same handle
        Tex *old = E.tex[c.handle];
        if (E.cur[0] == old || E.cur[1] == old)
            SetCur(NULL, NULL);
        Retire(old);
        E.tex[c.handle] = NULL;
    }
    double t0 = P.on > 0 ? Now() : 0;
    E.tex[c.handle] = MakeTex(c.base, c.desc);
    if (P.on > 0) {
        P.fr.texCreated++;
        P.fr.texMs += Now() - t0;
    }
    if (!E.tex[c.handle])
        Log("cannot create a %ux%u texture (format %d)", c.desc.width, c.desc.height, (int)c.desc.format);
}

void DoDestroyTexture(uint32_t h)
{
    Tex *t = GetTex(h);
    if (!t)
        return;
    if (E.cur[0] == t || E.cur[1] == t) {
        FlushPending();
        E.cur[0] = E.cur[0] == t ? NULL : E.cur[0];
        E.cur[1] = E.cur[1] == t ? NULL : E.cur[1];
    }
    if (E.passColor == t || E.passDepth == t)
        EndPass();
    E.tex[h] = NULL;
    Retire(t);
}

// queue.writeTexture, or ($B3_WEBGPU_UPLOAD=1) a staging buffer filled at creation (rows re-pitched to 256 bytes) and
// copyBufferToTexture in the current encoder. rowBytes / rows: one row's real bytes (texels or blocks) and the row count
void WriteTexture(const WGPUTexelCopyTextureInfo &dst, const void *data, size_t bytes, const WGPUTexelCopyBufferLayout &lay,
                  const WGPUExtent3D &ext, uint32_t rowBytes, uint32_t rows)
{
    if (P.on > 0) {
        P.fr.uploads++;
        P.fr.uploadKB += bytes / 1024.0;
    }
    if (!UploadMode()) {
        wgpuQueueWriteTexture(E.queue, &dst, data, bytes, &lay, &ext);
        return;
    }
    uint32_t pitch = AlignUp(rowBytes, 256);
    WGPUBufferDescriptor bd = WGPU_BUFFER_DESCRIPTOR_INIT;
    bd.usage = WGPUBufferUsage_CopySrc;
    bd.size = (uint64_t)pitch * rows;
    bd.mappedAtCreation = 1;
    WGPUBuffer b = wgpuDeviceCreateBuffer(E.device, &bd);
    if (!b)
        return;
    uint8_t *m = (uint8_t *)wgpuBufferGetMappedRange(b, 0, bd.size);
    if (m) {
        const uint8_t *s = (const uint8_t *)data;
        for (uint32_t y = 0; y < rows; y++) {
            size_t off = (size_t)y * lay.bytesPerRow;
            if (off + rowBytes <= bytes)
                memcpy(m + (size_t)y * pitch, s + off, rowBytes);
        }
    }
    wgpuBufferUnmap(b);
    EndPass();
    EnsureEncoder();
    WGPUTexelCopyBufferInfo src = WGPU_TEXEL_COPY_BUFFER_INFO_INIT;
    src.buffer = b;
    src.layout.bytesPerRow = pitch;
    src.layout.rowsPerImage = rows;
    wgpuCommandEncoderCopyBufferToTexture(E.enc, &src, &dst, &ext);
    wgpuBufferRelease(b);
}

void DoUpload(const UploadPayload &u, const uint8_t *data)
{
    Tex *t = GetTex(u.handle);
    if (!t || u.level >= t->desc.levels)
        return;
    uint32_t w = t->desc.width >> u.level, h = t->desc.height >> u.level;
    if (t->cube)
        h = w;
    if (!w) w = 1;
    if (!h) h = 1;
    if (E.enc && t->usedGen == E.encGen) {   // the current encoder still reads the old contents
        EndPass();
        Submit();
    }
    bool isBlock = t->desc.format == FMT_BC1 || t->desc.format == FMT_BC2 || t->desc.format == FMT_BC3;
    WGPUTexelCopyTextureInfo dst = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT;
    dst.texture = t->tex;
    dst.mipLevel = u.level;
    dst.origin.z = u.layer;
    WGPUTexelCopyBufferLayout lay = WGPU_TEXEL_COPY_BUFFER_LAYOUT_INIT;
    WGPUExtent3D ext = {w, h, 1};
    if (t->decode && isBlock) {
        static std::vector<uint8_t> tmp;
        tmp.resize((size_t)w * h * 4);
        DecodeBcToBgra(t->desc.format, data, u.rowBytes, w, h, tmp.data());
        if (t->fmt == WGPUTextureFormat_RGBA8Unorm)
            SwapRB(tmp.data(), tmp.size());
        lay.bytesPerRow = w * 4;
        lay.rowsPerImage = h;
        WriteTexture(dst, tmp.data(), tmp.size(), lay, ext, w * 4, h);
        return;
    }
    uint32_t rows = h, rowBytes = w * 4;
    if (isBlock) {   // whole blocks: the copy covers the level's physical size
        ext.width = AlignUp(w, 4);
        ext.height = AlignUp(h, 4);
        rows = ext.height / 4;
        rowBytes = ext.width / 4 * (t->desc.format == FMT_BC1 ? 8 : 16);
    }
    lay.bytesPerRow = u.rowBytes;
    lay.rowsPerImage = rows;
    if (t->fmt == WGPUTextureFormat_RGBA8Unorm && t->desc.format == FMT_BGRA8) {
        static std::vector<uint8_t> sw;
        sw.assign(data, data + u.bytes);
        SwapRB(sw.data(), sw.size());
        WriteTexture(dst, sw.data(), sw.size(), lay, ext, rowBytes, rows);
        return;
    }
    WriteTexture(dst, data, u.bytes, lay, ext, rowBytes, rows);
}

void DoCopyLayer(const CopyLayerPayload &c)
{
    Tex *a = GetTex(c.src), *b = GetTex(c.dst);
    if (!a || !b || a->desc.format != b->desc.format || a->depth)
        return;
    if (c.layer >= (b->cube ? 6u : 1u))
        return;
    uint32_t dw = b->desc.width, dh = b->cube ? b->desc.width : b->desc.height;
    FlushPending();
    EndPass();
    EnsureEncoder();
    if (a->desc.width == dw && a->desc.height == dh) {
        WGPUTexelCopyTextureInfo s = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT, d = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT;
        s.texture = a->tex;
        d.texture = b->tex;
        d.origin.z = c.layer;
        WGPUExtent3D ext = {dw, dh, 1};
        wgpuCommandEncoderCopyTextureToTexture(E.enc, &s, &d, &ext);
        a->usedGen = b->usedGen = E.encGen;
        return;
    }
    // other sizes: a filtered blit into a one-layer view of the cube face
    WGPUTextureViewDescriptor vd = WGPU_TEXTURE_VIEW_DESCRIPTOR_INIT;
    vd.format = b->fmt;
    vd.dimension = WGPUTextureViewDimension_2D;
    vd.baseMipLevel = 0;
    vd.mipLevelCount = 1;
    vd.baseArrayLayer = c.layer;
    vd.arrayLayerCount = 1;
    Tex face;
    memset(&face, 0, sizeof face);
    face.uid = ++E.nextUid;
    face.tex = b->tex;
    face.fmt = b->fmt;
    face.attach = wgpuTextureCreateView(b->tex, &vd);
    face.desc = b->desc;
    face.desc.height = dh;
    face.desc.flags = TEX_RENDER_TARGET | TEX_NOSCALE;
    face.base = face.desc;
    Tex *save[2] = {E.cur[0], E.cur[1]};
    SetCur(&face, NULL);
    PipelineState ps = PostState(NULL, NULL);
    DrawArgs da;
    PostArgs(da, &ps, E.postVS, E.blitPS);
    da.tex[0] = a;
    da.vertexCount = 3;
    DoDraw(da);
    EndPass();
    SetCur(NULL, NULL);
    wgpuTextureViewRelease(face.attach);
    b->usedGen = E.encGen;
    E.cur[0] = save[0];
    E.cur[1] = save[1];
}

void DoRescale(const RescalePayload &r)
{
    FlushPending();
    EndPass();
    Tex *save[2] = {E.cur[0], E.cur[1]};
    for (uint32_t h = 1; h < E.tex.size(); h++) {
        Tex *t = E.tex[h];
        if (!t || !(t->base.flags & (TEX_RENDER_TARGET | TEX_DEPTH)) || (t->base.flags & TEX_NOSCALE))
            continue;
        TextureDesc nd = t->base;
        nd.width = ScaleBy(t->base.width, r.kx);
        nd.height = ScaleBy(t->base.height, r.ky);
        if (nd.width == t->desc.width && nd.height == t->desc.height)
            continue;
        Tex *n = MakeTex(t->base, nd);
        if (!n)
            continue;
        if (!t->depth && !t->cube && t->fmt == n->fmt) {   // colour contents carried over with a filtered blit
            SetCur(n, NULL);
            PipelineState ps = PostState(NULL, NULL);
            DrawArgs da;
            PostArgs(da, &ps, E.postVS, E.blitPS);
            da.tex[0] = t;
            da.vertexCount = 3;
            DoDraw(da);
            EndPass();
        }
        SetCur(NULL, NULL);
        Tex old = *t;
        *t = *n;
        *n = old;
        Retire(n);
    }
    E.cur[0] = save[0];
    E.cur[1] = save[1];
}

void DoCreateShader(const ShaderPayload &p, const char *text)
{
    if (p.handle >= E.shaders.size())
        E.shaders.resize(p.handle + 1, NULL);
    E.shaders[p.handle] = MakeShader(p.stage, text);
    E.shaders[p.handle]->game = true;
}

void DoDrawCmd(const DrawPayload &d, const uint8_t *blobs)
{
    DrawArgs a;
    memset(&a, 0, sizeof a);
    a.ps = &d.state;
    a.vs = d.state.vs < E.shaders.size() ? E.shaders[d.state.vs] : NULL;
    a.fs = d.state.ps < E.shaders.size() ? E.shaders[d.state.ps] : NULL;
    const uint8_t *p = blobs;
    a.vsConst = p;
    a.vsBytes = d.vsBytes;
    p += AlignUp(d.vsBytes, 8);
    a.psConst = p;
    a.psBytes = d.psBytes;
    p += AlignUp(d.psBytes, 8);
    if (d.hasConstAttrs) {
        a.constAttrs = p;
        p += 256;
    }
    for (uint32_t s = 0; s < kMaxStreams; s++)
        if (d.streamBytes[s]) {
            a.streams[s] = p;
            a.streamBytes[s] = d.streamBytes[s];
            p += AlignUp(d.streamBytes[s], 8);
        }
    if (d.indexed) {
        a.indices = (const uint16_t *)p;
        p += AlignUp(d.vertexCount * 2, 8);
    }
    a.vertexCount = d.vertexCount;
    a.baseVertex = d.baseVertex;
    for (uint32_t t = 0; t < kMaxTextures; t++) {
        a.tex[t] = GetTex(d.textures[t]);
        a.smp[t] = d.samplers[t];
    }
    a.scissor = d.scissor;
    memcpy(a.blend, d.blendConstant, sizeof a.blend);
    a.stencilRef = d.stencilRef;
    DoDraw(a);
}

void Execute(const Header *h)
{
    const uint8_t *payload = (const uint8_t *)h + sizeof(Header);
    static int skip = -1;   // $B3_WEBGPU_SKIP (diagnostic bisect, 2026-12-02): 1 draws, 2 texture uploads, 4 clears,
    if (skip < 0) {         // 8 layer copies / rescales, 16 texture creation + destruction; the commands are dropped
        const char *e = getenv("B3_WEBGPU_SKIP");
        skip = e && *e ? atoi(e) : 0;
        if (skip)
            Log("diagnostic: B3_WEBGPU_SKIP=%d", skip);
    }
    if (skip) {
        uint32_t c = h->cmd;
        if (((skip & 1) && c == CMD_DRAW) || ((skip & 2) && c == CMD_UPLOAD) || ((skip & 4) && c == CMD_CLEAR) ||
            ((skip & 8) && (c == CMD_COPY_LAYER || c == CMD_RESCALE)) ||
            ((skip & 16) && (c == CMD_CREATE_TEXTURE || c == CMD_DESTROY_TEXTURE)))
            return;
        if (c == CMD_CLEAR && (skip & (32 | 64 | 128 | 256 | 512))) {   // parts of clears: 32 depth, 64 stencil,
            ClearPayload cp = *(const ClearPayload *)payload;          // 128 colour, 256 partial (drawn) clears,
            if (skip & 32)                                             // 512 whole-target clears (load ops)
                cp.flags &= ~CLEAR_DEPTH;
            if (skip & 64)
                cp.flags &= ~CLEAR_STENCIL;
            if (skip & 128)
                cp.flags &= ~CLEAR_COLOR;
            if (((skip & 256) && !cp.full) || ((skip & 512) && cp.full))
                return;
            DoClear(cp);
            return;
        }
    }
    switch (h->cmd) {
    case CMD_CREATE_TEXTURE: DoCreateTexture(*(const CreateTexturePayload *)payload); break;
    case CMD_DESTROY_TEXTURE: DoDestroyTexture(((const HandlePayload *)payload)->handle); break;
    case CMD_UPLOAD: DoUpload(*(const UploadPayload *)payload, payload + sizeof(UploadPayload)); break;
    case CMD_CREATE_SHADER:
        DoCreateShader(*(const ShaderPayload *)payload, (const char *)(payload + sizeof(ShaderPayload)));
        break;
    case CMD_SET_RT: {
        const SetRtPayload *s = (const SetRtPayload *)payload;
        SetCur(GetTex(s->color), GetTex(s->depth));
        break;
    }
    case CMD_CLEAR: DoClear(*(const ClearPayload *)payload); break;
    case CMD_DRAW: DoDrawCmd(*(const DrawPayload *)payload, payload + sizeof(DrawPayload)); break;
    case CMD_PRESENT: {
        static int readAt = -2;   // B3_WEBGPU_TESTREAD + TESTREADMODE bit 2: the read-back inside the frame
        static std::atomic<int> dummy;
        static std::vector<uint8_t> sink;
        if (readAt == -2)
            readAt = (EnvInt("B3_WEBGPU_TESTREADMODE") & 2) && EnvInt("B3_WEBGPU_TESTREAD") ? EnvInt("B3_WEBGPU_TESTREAD") : -1;
        uint32_t f = E.sh->framesDone.load(std::memory_order_relaxed);
        Tex *bb = GetTex(((const PresentPayload *)payload)->backBuffer);
        if (readAt >= 0 && f >= (uint32_t)readAt && f < (uint32_t)readAt + 25 && bb) {
            if (f == (uint32_t)readAt)
                Log("diagnostic: TESTREAD in the frame: 25 read-backs from present %u", f);
            sink.resize((size_t)bb->desc.width * bb->desc.height * 4);
            Tex *save[2] = {E.cur[0], E.cur[1]};
            ReadTexture(bb, bb->desc.width, bb->desc.height, sink.data(), &dummy);
            E.cur[0] = save[0];
            E.cur[1] = save[1];
        }
        DoPresent(*(const PresentPayload *)payload);
        break;
    }
    case CMD_READ: DoRead(*(const ReadPayload *)payload); break;
    case CMD_COPY_LAYER: DoCopyLayer(*(const CopyLayerPayload *)payload); break;
    case CMD_BEGIN_QUERY:
        if (PassFix() & 2) {   // no query set: the query answers "visible" at once
            uint32_t slot = ((const HandlePayload *)payload)->handle;
            E.sh->queryResult[slot].store(1, std::memory_order_relaxed);
            E.sh->queryReady[slot].store(1, std::memory_order_release);
            break;
        }
        if (E.openSlot < 0) {
            E.openSlot = (int)((const HandlePayload *)payload)->handle;
            E.openBegun = E.openEnded = false;
        }
        break;
    case CMD_END_QUERY:
        if (E.openSlot >= 0) {
            if (E.openBegun && !E.openEnded && E.pass)
                wgpuRenderPassEncoderEndOcclusionQuery(E.pass);
            if (!E.openBegun) {   // no draw came: nothing passed
                E.sh->queryResult[E.openSlot].store(0, std::memory_order_relaxed);
                E.sh->queryReady[E.openSlot].store(1, std::memory_order_release);
            }
            E.openSlot = -1;
        }
        break;
    case CMD_RESCALE: DoRescale(*(const RescalePayload *)payload); break;
    default: break;
    }
}

// One animation frame: every command the game thread has written, up to and including one present
// $B3_WEBGPU_ERRSCOPE=1: every Tick runs inside validation / out-of-memory / internal error scopes whose results are
// logged (the first 60): for a browser whose uncaptured-error callback does not reach this thread (Firefox in a worker)
void OnScope(WGPUPopErrorScopeStatus, WGPUErrorType type, WGPUStringView msg, void *, void *)
{
    static int n;
    if (type != WGPUErrorType_NoError && n++ < 60)
        Log("error scope %d: %.*s", (int)type, (int)msg.length, msg.data ? msg.data : "");
}

// ---- (wb9) early execution: a frame's commands run as soon as the game thread has written them ----
// $B3_WEBGPU_EARLY (default 1; 0 = wb8: everything in the animation frame that presents). The commands before a
// present are executed (and submitted, so the GPU starts on them) in a task of their own outside the animation frames:
// right after the tick that presented the frame before (an emscripten_set_timeout of 0), or when the game thread
// commits the frame's present (an Atomics.waitAsync on Shared::framesQueued, which PresentImpl notifies). The tick a
// present is due at then has only the post chain, the blit into the canvas and one submit left: the time the next
// vertical blank waits for no longer depends on the frame's draws (Firefox: 6 ms of them, longer than a 180 Hz
// animation frame; a present tick that ran past the blank showed the frame one blank late). Commands are never run past
// a present (the next frame draws into the back buffer the present reads), so this is at most one frame ahead, and
// not while the GPU in-flight limit holds the presents back.
int EarlyMode()
{
    static int v = -1;
    if (v < 0)
        v = getenv("B3_WEBGPU_EARLY") && *getenv("B3_WEBGPU_EARLY") ? atoi(getenv("B3_WEBGPU_EARLY")) : 1;
    return v;
}
bool g_earlyScheduled, g_earlyWaiting;
void EarlyRun();
void EarlyTimeout(void *) { g_earlyScheduled = false; EarlyRun(); }
void ScheduleEarly()
{
    if (!EarlyMode() || g_earlyScheduled || !E.running)
        return;
    g_earlyScheduled = true;
    emscripten_set_timeout(EarlyTimeout, 0.0, NULL);
}
void EarlyWoken(int32_t *, uint32_t, ATOMICS_WAIT_RESULT_T, void *) { g_earlyWaiting = false; EarlyRun(); }

void EarlyRun()
{
    Shared *sh = E.sh;
    if (!E.running || sh->quit.load(std::memory_order_acquire) || E.sh->state.load(std::memory_order_relaxed) < 0)
        return;
    if (InFlightLimit() > 0 && g_presentsSubmitted - g_presentsDone >= (uint32_t)InFlightLimit())
        return;   // the next Tick that may present runs the frame (and schedules this again)
    uint32_t queued = sh->framesQueued.load(std::memory_order_acquire);
    if (queued == sh->framesDone.load(std::memory_order_relaxed)) {
        // no complete frame in the ring: wait for the game thread's next present (whole frames only, so an occlusion
        // query or a pending clear is never split by an early submit)
        if (!g_earlyWaiting) {
            ATOMICS_WAIT_TOKEN_T tok = emscripten_atomic_wait_async((volatile void *)&sh->framesQueued, queued,
                                                                    EarlyWoken, NULL, EMSCRIPTEN_WAIT_ASYNC_INFINITY);
            if (EMSCRIPTEN_IS_VALID_WAIT_TOKEN(tok))
                g_earlyWaiting = true;
            else
                ScheduleEarly();   // committed meanwhile
        }
        return;
    }
    double t0 = P.on > 0 ? Now() : 0;
    Ring &r = sh->ring;
    bool ran = false, atPresent = false;
    for (;;) {
        uint64_t tail = r.tail.load(std::memory_order_relaxed);
        if (tail == r.head.load(std::memory_order_acquire))
            break;
        const Header *h = (const Header *)(r.base + (tail & (r.size - 1)));
        if (h->cmd == CMD_PRESENT || h->cmd == CMD_QUIT) {
            atPresent = true;
            break;
        }
        if (h->cmd != CMD_PAD)
            Execute(h);
        r.tail.store(tail + h->size, std::memory_order_release);
        ran = true;
    }
    if (ran)
        Submit();   // the GPU starts on the frame now (a pending clear stays pending: the next pass takes it)
    if (P.on > 0 && ran) {
        double d = Now() - t0;
        P.earlyMs += d;
        P.frameExec += d;
        P.earlyRuns++;
    }
    (void)atPresent;
}

bool Tick(double rafTime, void *)
{
    Shared *sh = E.sh;
    if (sh->quit.load(std::memory_order_acquire))
        return false;
    P.tickRaf = rafTime > 0 ? rafTime : Now();
    E.presentedThisTick = false;
    struct EarlyAtEnd {
        ~EarlyAtEnd() { ScheduleEarly(); }
    } earlyAtEnd;
    // (wb8) the cadence runs on the animation frame's own time stamp (steadier than the time this task starts); the
    // timeout loop without requestAnimationFrame gets no stamp
    double tickNow = rafTime > 0 ? rafTime : Now();
    CadenceTick(tickNow);
    if (ProfOn()) {
        double now = Now();
        if (P.lastTick > 0) {
            double d = now - P.lastTick;
            P.rafSum += d;
            if (d > P.rafMax)
                P.rafMax = d;
        }
        P.lastTick = now;
        P.tickStart = now;
        P.ticks++;
    }
    struct ProfTickEnd {
        double begin = P.on > 0 ? Now() : 0;
        ~ProfTickEnd()
        {
            if (P.on > 0) {
                double now = Now();
                P.frameExec += now - P.tickStart;
                if (E.presentedThisTick)
                    P.ptick.push_back((float)(now - begin));
            }
        }
    } profTickEnd;
    static int scoped = -1;
    if (scoped < 0) {
        const char *e = getenv("B3_WEBGPU_ERRSCOPE");
        scoped = e && *e == '1';
    }
    static const WGPUErrorFilter kFilters[3] = {WGPUErrorFilter_Validation, WGPUErrorFilter_OutOfMemory,
                                                WGPUErrorFilter_Internal};
    struct Scope {
        bool on;
        Scope(bool o) : on(o)
        {
            if (on)
                for (WGPUErrorFilter f : kFilters)
                    wgpuDevicePushErrorScope(E.device, f);
        }
        ~Scope()
        {
            if (!on)
                return;
            for (int i = 0; i < 3; i++) {
                WGPUPopErrorScopeCallbackInfo ci = WGPU_POP_ERROR_SCOPE_CALLBACK_INFO_INIT;
                ci.mode = WGPUCallbackMode_AllowSpontaneous;
                ci.callback = OnScope;
                wgpuDevicePopErrorScope(E.device, ci);
            }
        }
    } scope(scoped != 0);
    if (scoped) {   // B3_WEBGPU_ERRSCOPE=1 proves the reporting works: one deliberately invalid buffer at the first Tick
        static bool probed;
        if (!probed) {
            probed = true;
            WGPUBufferDescriptor bd = WGPU_BUFFER_DESCRIPTOR_INIT;
            bd.usage = WGPUBufferUsage_MapRead | WGPUBufferUsage_Vertex;
            bd.size = 16;
            WGPUBuffer b = wgpuDeviceCreateBuffer(E.device, &bd);
            if (b)
                wgpuBufferRelease(b);
        }
    }
    static int gapAt = -2, gapLeft = 0;   // $B3_WEBGPU_TESTGAP=N (diagnostic, wb7): after present N, 30 animation
    if (gapAt == -2) {                    // frames consume nothing (a game frame that takes half a second)
        const char *e = getenv("B3_WEBGPU_TESTGAP");
        gapAt = e && *e ? atoi(e) : -1;
    }
    if (gapAt >= 0 && sh->framesDone.load(std::memory_order_relaxed) == (uint32_t)gapAt) {
        gapAt = -1;
        gapLeft = 30;
        Log("diagnostic: TESTGAP: 30 animation frames without a game frame from present %u",
            sh->framesDone.load(std::memory_order_relaxed));
    }
    if (gapLeft > 0) {
        gapLeft--;
        if (KeepAlive())
            KeepAlivePresent();
        return true;
    }
    if (InFlightLimit() > 0 && g_presentsSubmitted - g_presentsDone >= (uint32_t)InFlightLimit()) {
        if (KeepAlive() == 1)
            KeepAlivePresent();
        if (P.on > 0) {
            P.skipInflight++;
            P.fr.skips++;
        }
        return true;   // the GPU is still on earlier frames: let this animation frame pass (see OnPresentWorkDone)
    }
    {   // $B3_WEBGPU_TESTREAD=N (diagnostic, wb7): from present N, one read-back of the back buffer per animation frame
        static int readAt = -2;   // for 25 frames, as a script's `shot` does, but without the game waiting for it
        static uint32_t lastRead;
        static std::atomic<int> dummy;
        static std::vector<uint8_t> sink;
        if (readAt == -2)
            readAt = EnvInt("B3_WEBGPU_TESTREAD") ? EnvInt("B3_WEBGPU_TESTREAD") : -1;
        uint32_t f = sh->framesDone.load(std::memory_order_relaxed);
        Tex *bb = GetTex(E.backBufferHandle);
        if (readAt >= 0 && f >= (uint32_t)readAt && f < (uint32_t)readAt + 25 && f != lastRead && bb &&
            !(EnvInt("B3_WEBGPU_TESTREADMODE") & 2)) {   // mode 2: in Execute, just before the frame's CMD_PRESENT
            lastRead = f;
            if (f == (uint32_t)readAt)
                Log("diagnostic: TESTREAD: 25 read-backs from present %u (mode %d)", f, EnvInt("B3_WEBGPU_TESTREADMODE"));
            sink.resize((size_t)bb->desc.width * bb->desc.height * 4);
            dummy.store(0);
            ReadTexture(bb, bb->desc.width, bb->desc.height, sink.data(), &dummy);
            if (EnvInt("B3_WEBGPU_TESTREADMODE") & 4) {   // mode 4: then 6 animation frames without a game frame,
                gapLeft = 6;                              // as when the game thread waits for its read-back
                return true;
            }
        }
    }
    E.presentedThisTick = false;
    struct KeepAliveAtEnd {
        ~KeepAliveAtEnd()
        {
            if (!E.presentedThisTick && KeepAlive() && !E.sh->quit.load(std::memory_order_relaxed))
                KeepAlivePresent();
        }
    } keepAliveAtEnd;
    Ring &r = sh->ring;
    bool any = false;
    for (;;) {
        uint64_t tail = r.tail.load(std::memory_order_relaxed);
        if (tail == r.head.load(std::memory_order_acquire)) {
            if (P.on > 0 && !E.presentedThisTick)
                (any ? P.starved : P.ticksIdle)++;   // the game thread had not finished a frame for this animation frame
            break;
        }
        any = true;
        const Header *h = (const Header *)(r.base + (tail & (r.size - 1)));
        uint32_t cmd = h->cmd, size = h->size;
        if (cmd == CMD_PRESENT) {   // (wb8) not before its time: left for a later animation frame
            const PresentPayload &pp = *(const PresentPayload *)((const uint8_t *)h + sizeof(Header));
            if (!PresentDue(pp, tickNow))
                break;
            PresentDone(pp, tickNow);
        }
        if (cmd != CMD_PAD)
            Execute(h);
        r.tail.store(tail + size, std::memory_order_release);
        if (cmd == CMD_PRESENT) {
            static int traceOn = -1;
            static uint32_t presents;
            if (traceOn < 0) {
                const char *e = getenv("B3_WEBGPU_TRACE");
                traceOn = e && *e == '1';
            }
            if (traceOn && ++presents % 120 == 0)
                Log("trace: present %u: draws %u: end[noshader %u, notarget %u, scissor %u, nopass %u, nopipe %u, recorded %u]",
                    presents, g_drawEnd[0], g_drawEnd[1], g_drawEnd[2], g_drawEnd[3], g_drawEnd[4], g_drawEnd[6],
                    g_drawEnd[7]);
            break;
        }
        if (cmd == CMD_QUIT) {
            sh->quit.store(1, std::memory_order_release);
            return false;
        }
    }
    return true;
}

// ---- start-up (asynchronous: each step is a callback on this thread's event loop) ----
void OnError(WGPUDevice const *, WGPUErrorType type, WGPUStringView msg, void *, void *)
{
    if (E.errors++ < 40)
        Log("error %d: %.*s", (int)type, (int)msg.length, msg.data);
}

void OnLost(WGPUDevice const *, WGPUDeviceLostReason reason, WGPUStringView msg, void *, void *)
{
    if (reason == WGPUDeviceLostReason_Destroyed || reason == WGPUDeviceLostReason_CallbackCancelled)
        return;
    Log("device lost (%d): %.*s", (int)reason, (int)msg.length, msg.data);
    E.sh->state.store(-1, std::memory_order_release);
}

void Fail(const char *why)
{
    Log("%s", why);
    E.sh->state.store(-1, std::memory_order_release);
}

EM_JS(int, b3_wgpu_has_raf, (), { return typeof requestAnimationFrame === 'function' ? 1 : 0; });

void CreateResources()
{
    CreateLayouts();
    WGPUBufferDescriptor bd = WGPU_BUFFER_DESCRIPTOR_INIT;
    bd.usage = WGPUBufferUsage_Vertex | WGPUBufferUsage_Index | WGPUBufferUsage_Uniform | WGPUBufferUsage_CopyDst;
    bd.size = kRingBytes;
    E.ring = wgpuDeviceCreateBuffer(E.device, &bd);
    WGPUQuerySetDescriptor qd = WGPU_QUERY_SET_DESCRIPTOR_INIT;
    qd.type = WGPUQueryType_Occlusion;
    qd.count = kMaxQueries;
    E.queries = wgpuDeviceCreateQuerySet(E.device, &qd);
    WGPUBufferDescriptor rd = WGPU_BUFFER_DESCRIPTOR_INIT;
    rd.usage = WGPUBufferUsage_QueryResolve | WGPUBufferUsage_CopySrc;
    rd.size = kMaxQueries * 8;
    E.queryResolve = wgpuDeviceCreateBuffer(E.device, &rd);
    for (QueryJob &j : E.jobs) {
        WGPUBufferDescriptor md = WGPU_BUFFER_DESCRIPTOR_INIT;
        md.usage = WGPUBufferUsage_MapRead | WGPUBufferUsage_CopyDst;
        md.size = kMaxQueries * 8;
        j.buffer = wgpuDeviceCreateBuffer(E.device, &md);
    }
    E.openSlot = -1;
    E.lastVsOff = E.lastPsOff = -1;
    E.lastConstOff = -1;
    E.upStart = E.upLen = 0;
    Log("executor: B3_WEBGPU_BATCH=%d%s", Batch(), ProfOn() ? ", B3_WEB_PROF on" : "");
    E.tex.resize(1, NULL);
    E.shaders.resize(1, NULL);
    // white 1x1 textures for the slots a shader declares and the game leaves empty
    TextureDesc w = {1, 1, 1, FMT_BGRA8, TEX_SAMPLED | TEX_NOSCALE};
    E.white2D = MakeTex(w, w);
    TextureDesc wc = w;
    wc.flags |= TEX_CUBE;
    E.whiteCube = MakeTex(wc, wc);
    uint32_t white = 0xFFFFFFFFu;
    for (int i = 0; i < 2; i++) {
        Tex *t = i ? E.whiteCube : E.white2D;
        for (uint32_t layer = 0; layer < (i ? 6u : 1u); layer++) {
            WGPUTexelCopyTextureInfo dst = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT;
            dst.texture = t->tex;
            dst.origin.z = layer;
            WGPUTexelCopyBufferLayout lay = WGPU_TEXEL_COPY_BUFFER_LAYOUT_INIT;
            lay.bytesPerRow = 4;
            lay.rowsPerImage = 1;
            WGPUExtent3D ext = {1, 1, 1};
            wgpuQueueWriteTexture(E.queue, &dst, &white, 4, &lay, &ext);
        }
    }
    E.postVS = MakeShader(STAGE_VERTEX, kWgslPostVS);
    std::string common(kWgslPostCommon);
    E.resolvePS = MakeShader(STAGE_PIXEL, (common + kWgslResolvePS).c_str());
    E.fxaaPS = MakeShader(STAGE_PIXEL, (common + kWgslFxaaPS).c_str());
    E.casPS = MakeShader(STAGE_PIXEL, (common + kWgslCasPS).c_str());
    E.blitPS = MakeShader(STAGE_PIXEL, (common + kWgslBlitPS).c_str());
    E.overlayVS = MakeShader(STAGE_VERTEX, kWgslOverlayVS);
    E.overlayPS = MakeShader(STAGE_PIXEL, kWgslOverlayPS);
    for (int i = 0; i < 4; i++)
        E.clearPS[i] = MakeShader(STAGE_PIXEL, WgslClearPS((i & 1) != 0, (i & 2) != 0));
}

void OnDevice(WGPURequestDeviceStatus status, WGPUDevice device, WGPUStringView message, void *, void *)
{
    if (status != WGPURequestDeviceStatus_Success || !device) {
        Log("requestDevice: %.*s", (int)message.length, message.data ? message.data : "");
        Fail("no WebGPU device");
        return;
    }
    E.device = device;
    E.queue = wgpuDeviceGetQueue(device);
    WGPUEmscriptenSurfaceSourceCanvasHTMLSelector src = WGPU_EMSCRIPTEN_SURFACE_SOURCE_CANVAS_HTML_SELECTOR_INIT;
    src.selector = SV(E.sh->canvas);
    WGPUSurfaceDescriptor sd = WGPU_SURFACE_DESCRIPTOR_INIT;
    sd.nextInChain = &src.chain;
    E.surface = wgpuInstanceCreateSurface(E.instance, &sd);
    if (!E.surface) {
        Fail("cannot create a surface from the canvas (is the OffscreenCanvas transferred to this thread?)");
        return;
    }
    WGPUSurfaceCapabilities caps = WGPU_SURFACE_CAPABILITIES_INIT;
    E.surfaceFormat = WGPUTextureFormat_BGRA8Unorm;
    if (wgpuSurfaceGetCapabilities(E.surface, E.adapter, &caps) == WGPUStatus_Success && caps.formatCount) {
        E.surfaceFormat = caps.formats[0];
        for (size_t i = 0; i < caps.formatCount; i++)
            if (caps.formats[i] == WGPUTextureFormat_BGRA8Unorm || caps.formats[i] == WGPUTextureFormat_RGBA8Unorm) {
                E.surfaceFormat = caps.formats[i];
                break;
            }
    }
    wgpuSurfaceCapabilitiesFreeMembers(caps);
    {   // one line with every compatibility switch (the Safari / Firefox test pages read it from the page log)
        WGPUAdapterInfo info = WGPU_ADAPTER_INFO_INIT;
        char ad[200] = "?";
        if (wgpuAdapterGetInfo(E.adapter, &info) == WGPUStatus_Success) {
            snprintf(ad, sizeof ad, "%.*s / %.*s / %.*s", (int)info.vendor.length, info.vendor.data ? info.vendor.data : "",
                     (int)info.architecture.length, info.architecture.data ? info.architecture.data : "",
                     (int)info.description.length, info.description.data ? info.description.data : "");
            wgpuAdapterInfoFreeMembers(info);
        }
        Log("compat: BC %s, RGBA %d, NOMIPS %d, SAMPLER %d, NOBGRAVTX %d, UPLOAD %d, KEEPALIVE %d, surface format %s; "
            "adapter %s", E.hasBC ? "native" : "decoded", Rgba(), NoMips(), SamplerMode(), NoBgraVtx(), UploadMode(),
            KeepAlive(), E.surfaceFormat == WGPUTextureFormat_BGRA8Unorm ? "bgra8unorm"
                         : E.surfaceFormat == WGPUTextureFormat_RGBA8Unorm ? "rgba8unorm" : "other", ad);
    }
    uint32_t w = E.sh->outW.load(), h = E.sh->outH.load();
    ConfigureSurface(w ? w : 640, h ? h : 480);
    CreateResources();
    LoadWarm();   // (wb9) the pipelines earlier sessions listed, created asynchronously
    E.sh->hasBC = E.hasBC ? 1 : 0;
    E.running = true;
    E.sh->state.store(1, std::memory_order_release);
    if (b3_wgpu_has_raf())
        emscripten_request_animation_frame_loop(Tick, NULL);
    else
        emscripten_set_timeout_loop(Tick, 16.0, NULL);
}

void OnAdapter(WGPURequestAdapterStatus status, WGPUAdapter adapter, WGPUStringView message, void *, void *)
{
    if (status != WGPURequestAdapterStatus_Success || !adapter) {
        Log("requestAdapter: %.*s", (int)message.length, message.data ? message.data : "");
        Fail("no WebGPU adapter");
        return;
    }
    E.adapter = adapter;
    const char *noBc = getenv("B3_WEBGPU_NOBC");
    E.hasBC = wgpuAdapterHasFeature(adapter, WGPUFeatureName_TextureCompressionBC) && !(noBc && *noBc == '1');
    WGPUFeatureName feat[2];
    size_t nf = 0;
    if (E.hasBC)
        feat[nf++] = WGPUFeatureName_TextureCompressionBC;
    WGPUDeviceDescriptor dd = WGPU_DEVICE_DESCRIPTOR_INIT;
    dd.requiredFeatureCount = nf;
    dd.requiredFeatures = feat;
    dd.uncapturedErrorCallbackInfo.callback = OnError;
    dd.deviceLostCallbackInfo.mode = WGPUCallbackMode_AllowSpontaneous;
    dd.deviceLostCallbackInfo.callback = OnLost;
    WGPURequestDeviceCallbackInfo ci = WGPU_REQUEST_DEVICE_CALLBACK_INFO_INIT;
    ci.mode = WGPUCallbackMode_AllowSpontaneous;
    ci.callback = OnDevice;
    wgpuAdapterRequestDevice(adapter, &dd, ci);
}

} // namespace

void RenderThreadEntry(Shared *shared)
{
    E.sh = shared;
    E.nextUid = 0;
    E.instance = wgpuCreateInstance(NULL);
    if (!E.instance) {
        Fail("wgpuCreateInstance failed (no WebGPU in this browser?)");
        return;
    }
    WGPURequestAdapterOptions ao = WGPU_REQUEST_ADAPTER_OPTIONS_INIT;
    ao.powerPreference = WGPUPowerPreference_HighPerformance;
    WGPURequestAdapterCallbackInfo ci = WGPU_REQUEST_ADAPTER_CALLBACK_INFO_INIT;
    ci.mode = WGPUCallbackMode_AllowSpontaneous;
    ci.callback = OnAdapter;
    wgpuInstanceRequestAdapter(E.instance, &ao, ci);
}

} // namespace webgpu
} // namespace gfx
