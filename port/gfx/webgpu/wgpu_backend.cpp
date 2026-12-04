// PC port, browser build: the WebGPU backend of port/gfx/gfx.h (docs/research/pc-port-web.md "WebGPU backend").
//
// This file is the game-thread half: every gfx.h call is turned into a record in a shared-memory command ring
// (wgpu_protocol.h) and the render thread (wgpu_exec.cpp), which owns the device and the canvas, executes it, one
// frame per animation frame. Handles (textures, shaders) are allocated here, so every call returns at once; what
// the game thread needs to know about its textures (sizes, for clipping rectangles to the target) it keeps a mirror
// of. The calls that return data (read-backs) wait for the render thread, with a time limit.
//
// Start-up: Init creates the shared state, starts the render thread as a pthread that owns the page's canvas
// (emscripten_pthread_attr_settransferredcanvases), and waits for it to report a device (the adapter and device
// requests are asynchronous JavaScript promises resolved on that thread's own event loop, which is why it is a
// thread of its own). If it reports failure (no WebGPU, no adapter) Init returns false and gfx::Init falls back to
// the headless backend.
#include "../gfx.h"
#include "wgpu_protocol.h"

#include <port/settings.h>

#include <emscripten/emscripten.h>
#include <emscripten/threading.h>
#include <pthread.h>

#include <algorithm>
#include <chrono>
#include <math.h>
#include <new>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <thread>
#include <unordered_map>
#include <vector>

// port/web/platform/browserfs.cpp (weak: the backend's standalone test links without it)
extern "C" __attribute__((weak)) void b3_prof_disc(double *readMs, double *xhrMs, unsigned *xhrN);
extern "C" __attribute__((weak)) void b3_prof_timer(double *lateMaxMs, unsigned *late);   // win32.cpp
__attribute__((weak)) unsigned PortBlanksPerSwap();
__attribute__((weak)) bool PortInterpPacing();   // port/render/interp.cpp   // port/xd3d/device.cpp (the game's presentation interval)
extern "C" __attribute__((weak)) void b3_prof_wait(double *waitMs, unsigned *waits, double *sleepMs);   // win32.cpp
static double ProfBlocked()   // the calling thread's ms in WaitFor* and Sleep so far
{
    double w = 0, s = 0;
    unsigned n = 0;
    if (b3_prof_wait)
        b3_prof_wait(&w, &n, &s);
    return w + s;
}
static void ProfDisc(double *readMs, double *xhrMs, unsigned *xhrN)
{
    *readMs = *xhrMs = 0;
    *xhrN = 0;
    if (b3_prof_disc)
        b3_prof_disc(readMs, xhrMs, xhrN);
}

namespace gfx {
namespace webgpu {
namespace {

struct Mirror {
    bool live;
    TextureDesc base, desc;
};

struct State {
    Shared *sh;
    bool dead;
    uint64_t head;   // the producer's own copy of ring.head
    uint8_t *rec;    // the record being written (Begin .. Commit)
    uint32_t recSize;
    std::vector<Mirror> tex;
    std::vector<uint32_t> freeTex;
    std::unordered_map<uint64_t, Shader> shaders;
    uint32_t nextShader;
    Texture backBuffer, rtColor, rtDepth;
    pthread_t thread;
    uint32_t winW, winH;
};
State S;
std::atomic<uint32_t> s_preOutW(0), s_preOutH(0);   // b3_wgpu_set_output_size before Init

// (wb8) $B3_WEB_PROF=1: the game thread's frame, a "prof gt" line every 120 presents: the time from the end of one
// Present's pacing wait to the next Present (game update + recording; split into the draws' recording, waits for room
// in the command ring and disc reads), and the pacing wait itself
struct GProf {
    int on = -1;
    double lastEnd, recMs, ringMs, discBase, xhrBase, blockBase;
    unsigned xhrBaseN;
    std::vector<float> frame, pace, rec, ring, disc, block, blanks;
};
GProf G;
bool GProfOn()
{
    if (G.on < 0) {
        const char *e = getenv("B3_WEB_PROF");
        G.on = e && *e && *e != '0';
    }
    return G.on > 0;
}

uint32_t AlignUp8(uint32_t v) { return (v + 7) & ~7u; }
void SleepUs(int us) { std::this_thread::sleep_for(std::chrono::microseconds(us)); }

bool Alive()
{
    if (S.dead)
        return false;
    if (S.sh->state.load(std::memory_order_acquire) < 0 || S.sh->quit.load(std::memory_order_acquire)) {
        S.dead = true;
        fprintf(stderr, "deburn3: webgpu: the render thread stopped: drawing is off\n");
        return false;
    }
    return true;
}

// ---- the ring (single producer) ----
// A record of `payload` bytes: waits for room (the render thread frees it one frame per animation frame, so a hidden
// tab stalls the game here, which is the wanted pause). NULL if the render thread is gone.
uint8_t *Begin(uint32_t cmd, uint32_t payload)
{
    if (!Alive())
        return NULL;
    Ring &r = S.sh->ring;
    uint32_t size = AlignUp8((uint32_t)sizeof(Header) + payload);
    if (size > r.size / 2) {
        fprintf(stderr, "deburn3: webgpu: a %u byte command does not fit the %u byte ring\n", size, r.size);
        return NULL;
    }
    uint32_t spins = 0;
    for (;;) {
        uint64_t tail = r.tail.load(std::memory_order_acquire);
        uint32_t off = (uint32_t)(S.head & (r.size - 1)), toEnd = r.size - off;
        if (toEnd < size) {   // the record would wrap: fill the end with a PAD record first
            if (S.head + toEnd - tail <= r.size) {
                Header *h = (Header *)(r.base + off);
                h->size = toEnd;
                h->cmd = CMD_PAD;
                S.head += toEnd;
                r.head.store(S.head, std::memory_order_release);
                continue;
            }
        } else if (S.head + size - tail <= r.size) {
            Header *h = (Header *)(r.base + off);
            h->size = size;
            h->cmd = cmd;
            S.rec = (uint8_t *)h;
            S.recSize = size;
            return S.rec + sizeof(Header);
        }
        if ((++spins & 1023) == 0 && !Alive())
            return NULL;
        double t0 = G.on > 0 ? emscripten_get_now() : 0;
        SleepUs(spins < 100 ? 50 : 500);
        if (G.on > 0)
            G.ringMs += emscripten_get_now() - t0;
    }
}

void Commit()
{
    if (!S.rec)
        return;
    S.head += S.recSize;
    S.rec = NULL;
    S.sh->ring.head.store(S.head, std::memory_order_release);
}

// ---- textures ----
Texture CreateTextureImpl(const TextureDesc &dIn)
{
    TextureDesc d = dIn;
    if ((d.flags & (TEX_RENDER_TARGET | TEX_DEPTH)) && !(d.flags & TEX_NOSCALE)) {
        d.width = ScaledW(d.width);
        d.height = ScaledH(d.height);
    }
    if (d.format == FMT_NONE || !d.width || !d.height)
        return 0;
    if (!d.levels)
        d.levels = 1;
    uint32_t h;
    if (!S.freeTex.empty()) {
        h = S.freeTex.back();
        S.freeTex.pop_back();
    } else {
        h = (uint32_t)S.tex.size();
        S.tex.push_back(Mirror());
    }
    S.tex[h].live = true;
    S.tex[h].base = dIn;
    S.tex[h].desc = d;
    uint8_t *p = Begin(CMD_CREATE_TEXTURE, sizeof(CreateTexturePayload));
    if (p) {
        CreateTexturePayload *c = (CreateTexturePayload *)p;
        memset(c, 0, sizeof *c);
        c->handle = h;
        c->desc = d;
        c->base = dIn;
        Commit();
    }
    return h;
}

Mirror *Get(Texture t) { return t && t < S.tex.size() && S.tex[t].live ? &S.tex[t] : NULL; }

void DestroyTextureImpl(Texture t)
{
    Mirror *m = Get(t);
    if (!m || t == S.backBuffer)
        return;
    if (S.rtColor == t) S.rtColor = 0;
    if (S.rtDepth == t) S.rtDepth = 0;
    m->live = false;
    S.freeTex.push_back(t);
    if (uint8_t *p = Begin(CMD_DESTROY_TEXTURE, sizeof(HandlePayload))) {
        ((HandlePayload *)p)->handle = t;
        Commit();
    }
}

bool IsBlock(Format f) { return f == FMT_BC1 || f == FMT_BC2 || f == FMT_BC3; }

void UploadImpl(Texture t, uint32_t level, uint32_t layer, const void *data, uint32_t rowBytes)
{
    Mirror *m = Get(t);
    if (!m || level >= m->desc.levels || !data)
        return;
    uint32_t w = m->desc.width >> level, h = m->desc.height >> level;
    if (m->desc.flags & TEX_CUBE)
        h = w;
    if (!w) w = 1;
    if (!h) h = 1;
    uint32_t rows = IsBlock(m->desc.format) ? (h + 3) / 4 : h;
    uint32_t bytes = rowBytes * rows;
    uint8_t *p = Begin(CMD_UPLOAD, sizeof(UploadPayload) + bytes);
    if (!p)
        return;
    UploadPayload *u = (UploadPayload *)p;
    u->handle = t;
    u->level = level;
    u->layer = layer;
    u->rowBytes = rowBytes;
    u->bytes = bytes;
    u->pad = 0;
    memcpy(p + sizeof(UploadPayload), data, bytes);
    Commit();
}

Texture BackBufferImpl() { return S.backBuffer; }

// ---- shaders (WGSL: the backend asks xd3d for it with shaderLang) ----
Shader CreateShaderImpl(ShaderStage stage, const char *wgsl)
{
    uint64_t key = 0xcbf29ce484222325ull ^ (uint64_t)stage;
    for (const char *c = wgsl; *c; c++)
        key = (key ^ (uint8_t)*c) * 0x100000001b3ull;
    auto it = S.shaders.find(key);
    if (it != S.shaders.end())
        return it->second;
    uint32_t len = (uint32_t)strlen(wgsl);
    uint8_t *p = Begin(CMD_CREATE_SHADER, sizeof(ShaderPayload) + len + 1);
    if (!p)
        return 0;
    Shader h = ++S.nextShader;
    ShaderPayload *sp = (ShaderPayload *)p;
    sp->handle = h;
    sp->stage = stage;
    sp->length = len;
    sp->pad = 0;
    memcpy(p + sizeof(ShaderPayload), wgsl, len + 1);
    Commit();
    S.shaders[key] = h;
    return h;
}

// ---- targets, clears, draws ----
void SetRenderTargetImpl(Texture color, Texture depth)
{
    S.rtColor = color;
    S.rtDepth = depth;
    if (uint8_t *p = Begin(CMD_SET_RT, sizeof(SetRtPayload))) {
        ((SetRtPayload *)p)->color = color;
        ((SetRtPayload *)p)->depth = depth;
        Commit();
    }
}

// The size of what is drawn into: the smaller of the colour and depth targets
bool TargetSize(uint32_t *w, uint32_t *h)
{
    Mirror *c = Get(S.rtColor), *d = Get(S.rtDepth);
    if (!c && !d)
        return false;
    *w = c ? c->desc.width : d->desc.width;
    *h = c ? c->desc.height : d->desc.height;
    if (c && d) {
        if (d->desc.width < *w) *w = d->desc.width;
        if (d->desc.height < *h) *h = d->desc.height;
    }
    return true;
}

// `r` is in the game's pixels; the result in the image's (gfx.h RenderScaleX: each edge scaled and rounded, so
// adjacent rectangles stay adjacent); false if nothing is left of it
bool ClipRect(const Rect &r, Rect *out, bool *full)
{
    uint32_t w, h;
    if (!TargetSize(&w, &h))
        return false;
    float kx = RenderScaleX(), ky = RenderScaleY();
    int32_t rx0 = r.x, ry0 = r.y, rx1 = r.x + r.w, ry1 = r.y + r.h;
    if (kx != 1.0f || ky != 1.0f) {
        rx0 = (int32_t)floorf((float)rx0 * kx + 0.5f);
        ry0 = (int32_t)floorf((float)ry0 * ky + 0.5f);
        rx1 = (int32_t)floorf((float)rx1 * kx + 0.5f);
        ry1 = (int32_t)floorf((float)ry1 * ky + 0.5f);
    }
    int32_t x0 = rx0 < 0 ? 0 : rx0, y0 = ry0 < 0 ? 0 : ry0;
    int32_t x1 = rx1, y1 = ry1;
    if (x1 > (int32_t)w) x1 = (int32_t)w;
    if (y1 > (int32_t)h) y1 = (int32_t)h;
    if (x1 <= x0 || y1 <= y0)
        return false;
    *out = {x0, y0, x1 - x0, y1 - y0};
    if (full)
        *full = x0 == 0 && y0 == 0 && x1 == (int32_t)w && y1 == (int32_t)h;
    return true;
}

void ClearImpl(uint32_t flags, const Rect &rect, uint32_t argb, float depth, uint8_t stencil)
{
    Rect r;
    bool full = false;
    if (!ClipRect(rect, &r, &full))
        return;
    if (uint8_t *p = Begin(CMD_CLEAR, sizeof(ClearPayload))) {
        ClearPayload *c = (ClearPayload *)p;
        c->flags = flags;
        c->rect = r;
        c->argb = argb;
        c->depth = depth;
        c->stencil = stencil;
        c->full = full;
        Commit();
    }
}

bool ReadImpl(uint32_t kind, Texture t, void *out, uint32_t width, uint32_t height);
uint32_t g_drawsThisFrame;

void DrawImpl(const DrawCall &dc)
{
    if (!dc.vertexCount)
        return;
    {   // (wb7 diagnostic) B3_WEBGPU_TESTGREADMID=N: from game frame N, 25 frames: a back-buffer read-back by the game
        // thread before the frame's 4th draw (inside the frame, as a script's `shot` can come)
        static int gm = -2;
        if (gm == -2) {
            const char *e = getenv("B3_WEBGPU_TESTGREADMID");
            gm = e && *e ? atoi(e) : -1;
        }
        uint32_t f = S.sh->framesQueued.load(std::memory_order_relaxed);
        if (gm >= 0 && f >= (uint32_t)gm && f < (uint32_t)gm + 25 && ++g_drawsThisFrame == 4) {
            Mirror *m = Get(S.backBuffer);
            if (m) {
                static std::vector<uint8_t> px;
                px.resize((size_t)m->desc.width * m->desc.height * 4);
                bool ok = ReadImpl(READ_BACKBUFFER, S.backBuffer, px.data(), m->desc.width, m->desc.height);
                fprintf(stderr, "deburn3: webgpu: diagnostic: TESTGREADMID frame %u: %s\n", f, ok ? "ok" : "failed");
            }
        }
    }
    struct RecTime {
        double t0 = G.on > 0 ? emscripten_get_now() : 0;
        ~RecTime()
        {
            if (G.on > 0)
                G.recMs += emscripten_get_now() - t0;
        }
    } recTime;
    Rect sc;
    if (!ClipRect(dc.scissor, &sc, NULL))
        return;
    // the streams the attributes use (stream 15 is the constant stream: constantAttributes)
    bool used[kMaxStreams] = {};
    bool wantConst = false;
    for (uint32_t i = 0; i < kMaxAttributes; i++) {
        const VertexAttribute &a = dc.state.attributes[i];
        if (a.format == VF_NONE || a.stream >= kMaxStreams - 1)
            wantConst = true;
        else
            used[a.stream] = true;
    }
    uint32_t bytes = (uint32_t)sizeof(DrawPayload) + AlignUp8(dc.vsConstantBytes) + AlignUp8(dc.psConstantBytes);
    bool constAttrs = wantConst && dc.constantAttributes;
    if (constAttrs)
        bytes += 256;
    for (uint32_t b = 0; b < kMaxStreams - 1; b++)
        if (used[b])
            bytes += AlignUp8(dc.streams[b].bytes);
    if (dc.indices)
        bytes += AlignUp8(dc.vertexCount * 2);
    uint8_t *p = Begin(CMD_DRAW, bytes);
    if (!p)
        return;
    DrawPayload *d = (DrawPayload *)p;
    memset(d, 0, sizeof *d);
    d->state = dc.state;
    d->vertexCount = dc.vertexCount;
    d->indexed = dc.indices != NULL;
    d->baseVertex = dc.baseVertex;
    d->stencilRef = dc.stencilRef;
    for (uint32_t t = 0; t < kMaxTextures; t++) {
        d->textures[t] = dc.textures[t];
        d->samplers[t] = dc.samplers[t];
    }
    d->scissor = sc;
    memcpy(d->blendConstant, dc.blendConstant, sizeof d->blendConstant);
    d->vsBytes = dc.vsConstantBytes;
    d->psBytes = dc.psConstantBytes;
    d->hasConstAttrs = constAttrs;
    uint8_t *q = p + sizeof(DrawPayload);
    if (dc.vsConstantBytes) {
        memcpy(q, dc.vsConstants, dc.vsConstantBytes);
        q += AlignUp8(dc.vsConstantBytes);
    }
    if (dc.psConstantBytes) {
        memcpy(q, dc.psConstants, dc.psConstantBytes);
        q += AlignUp8(dc.psConstantBytes);
    }
    if (constAttrs) {
        memcpy(q, dc.constantAttributes, 256);
        q += 256;
    }
    for (uint32_t b = 0; b < kMaxStreams - 1; b++)
        if (used[b] && dc.streams[b].bytes) {
            d->streamBytes[b] = dc.streams[b].bytes;
            memcpy(q, dc.streams[b].data, dc.streams[b].bytes);
            q += AlignUp8(dc.streams[b].bytes);
        }
    if (dc.indices) {
        memcpy(q, dc.indices, dc.vertexCount * 2);
        q += AlignUp8(dc.vertexCount * 2);
    }
    Commit();
}

// ---- frames ----
// The render thread draws one frame per animation frame; the game thread may be this many presents ahead of it
const uint32_t kFramesAhead = 2;

// (wb8) $B3_WEB_PACE (default 1): the render thread paces the game. port/xd3d/device.cpp then skips its frame limiter
// (b3_wgpu_paces), every present carries the limiter's rate (PresentPayload::hz) and the render thread presents one
// frame per 1 / hz s (times the frame's blanks) on the animation frames; the game thread waits for those presents and
// may be $B3_WEB_AHEAD (default 1) frames ahead. Off: the wb7 scheme (the game's limiter, 2 frames ahead).
// Not with the interpolated FRAME RATE modes (interp.cpp paces those itself) or an unlimited frame rate.
int WebPace()
{
    static int v = -1;
    if (v < 0) {
        const char *e = getenv("B3_WEB_PACE");
        v = e && *e ? atoi(e) : 1;
    }
    return v;
}
bool PacedNow()
{
    return WebPace() && S.sh && !S.dead && S.sh->state.load(std::memory_order_relaxed) == 1 &&
           !S.sh->quit.load(std::memory_order_relaxed) && PortSettingsGet().fps > 0.0f &&
           !(PortInterpPacing && PortInterpPacing());
}
uint32_t FramesAhead()
{
    static int v = -1;
    if (v < 0) {
        const char *e = getenv("B3_WEB_AHEAD");
        v = e && *e ? atoi(e) : 1;
        if (v < 1) v = 1;
        if (v > 3) v = 3;
    }
    return PacedNow() ? (uint32_t)v : kFramesAhead;
}

void FillPostSettings(uint32_t *fxaa, float *sharpen, uint32_t *ssaa, float *aspect, char *overlay)
{
    const PortSettings &st = PortSettingsGet();
    *fxaa = st.antiAlias == AA_FXAA;
    *sharpen = (float)st.sharpen / 100.0f;
    *ssaa = (uint32_t)SupersampleFactor();
    *aspect = DisplayAspect();
    const char *text = OverlayText();
    snprintf(overlay, 128, "%s", text ? text : "");
}

void GProfLine()
{
    size_t n = G.frame.size();
    auto stats = [n](std::vector<float> &v, double *avg, double *p99, double *mx) {
        double s = 0;
        for (float x : v) s += x;
        std::vector<float> c = v;
        std::sort(c.begin(), c.end());
        *avg = s / n;
        *p99 = c[(size_t)(n * 0.99) < n ? (size_t)(n * 0.99) : n - 1];
        *mx = c[n - 1];
    };
    double fa, fp, fm, pa, pp, pm, ra, rp, rm, wa, wp, wm, da, dp, dm;
    stats(G.frame, &fa, &fp, &fm);
    stats(G.pace, &pa, &pp, &pm);
    stats(G.rec, &ra, &rp, &rm);
    stats(G.ring, &wa, &wp, &wm);
    stats(G.disc, &da, &dp, &dm);
    double ba, bp, bm, ca, cp, cm;
    stats(G.block, &ba, &bp, &bm);
    std::vector<float> cpu(n);
    unsigned two = 0, late = 0;   // frames of the game's 30 Hz scenes; frames longer than their blanks (+1.5 ms)
    for (size_t i = 0; i < n; i++) {
        cpu[i] = G.frame[i] - G.block[i];
        two += G.blanks[i] > 1.0f;
        late += G.frame[i] > G.blanks[i] * 16.68f + 1.5f;
    }
    stats(cpu, &ca, &cp, &cm);
    double readMs, xhrMs, tLate = 0;
    unsigned xhrN, tLateN = 0;
    ProfDisc(&readMs, &xhrMs, &xhrN);
    if (b3_prof_timer)
        b3_prof_timer(&tLate, &tLateN);
    fprintf(stderr, "deburn3: webgpu: prof gt: frame ms avg %.2f p99 %.2f max %.2f | busy ms avg %.2f p99 %.2f max %.2f | "
            "blocked ms avg %.2f p99 %.2f max %.2f | record ms avg %.2f max %.2f | ring wait avg %.2f max %.2f | disc ms avg "
            "%.2f max %.2f (%u xhr, %.1f ms) | pace wait avg %.2f p99 %.2f max %.2f | 30hz %u late %u | timer late %u max "
            "%.2f\n",
            fa, fp, fm, ca, cp, cm, ba, bp, bm, ra, rm, wa, wm, da, dm, xhrN - G.xhrBaseN, xhrMs - G.xhrBase, pa, pp, pm,
            two, late, tLateN, tLate);
    G.xhrBaseN = xhrN;
    G.xhrBase = xhrMs;
    G.frame.clear(); G.pace.clear(); G.rec.clear(); G.ring.clear(); G.disc.clear(); G.block.clear(); G.blanks.clear();
}

void PresentImpl()
{
    double profIn = 0;
    if (GProfOn()) {
        profIn = emscripten_get_now();
        double readMs, xhrMs;
        unsigned xhrN;
        ProfDisc(&readMs, &xhrMs, &xhrN);
        if (G.lastEnd > 0) {
            G.frame.push_back((float)(profIn - G.lastEnd));
            G.rec.push_back((float)G.recMs);
            G.ring.push_back((float)G.ringMs);
            G.disc.push_back((float)(readMs - G.discBase));
            G.block.push_back((float)(ProfBlocked() - G.blockBase));
            G.blanks.push_back(PortBlanksPerSwap ? (float)PortBlanksPerSwap() : 1.0f);
        }
        G.discBase = readMs;
        G.blockBase = ProfBlocked();
        G.recMs = G.ringMs = 0;
    }
    g_drawsThisFrame = 0;
    if (uint8_t *p = Begin(CMD_PRESENT, sizeof(PresentPayload))) {
        PresentPayload *pp = (PresentPayload *)p;
        memset(pp, 0, sizeof *pp);
        pp->backBuffer = S.backBuffer;
        FillPostSettings(&pp->fxaa, &pp->sharpen, &pp->ssaa, &pp->aspect, pp->overlay);
        pp->blanks = PortBlanksPerSwap ? PortBlanksPerSwap() : 1;
        pp->hz = PacedNow() ? PortSettingsGet().fps : 0.0f;
        Commit();
        S.sh->framesQueued.fetch_add(1, std::memory_order_release);
        // (wb9) the render thread's early execution waits for this (Atomics.waitAsync: wgpu_exec.cpp EarlyRun)
        emscripten_futex_wake((volatile void *)&S.sh->framesQueued, 0x7FFFFFFF);
    }
    {   // (wb7 diagnostics) from game frame N, for 25 frames: B3_WEBGPU_TESTGREAD=N a back-buffer read-back by the
        // game thread (it waits for it, as a script's `shot` does), B3_WEBGPU_TESTFS=N a 3.6 MB file written to the
        // in-memory file system (the shot's PNG), without the read-back
        static int gr = -2, fs = -2;
        if (gr == -2) {
            const char *e = getenv("B3_WEBGPU_TESTGREAD");
            gr = e && *e ? atoi(e) : -1;
            e = getenv("B3_WEBGPU_TESTFS");
            fs = e && *e ? atoi(e) : -1;
        }
        uint32_t f = S.sh->framesQueued.load(std::memory_order_relaxed);
        if (gr >= 0 && f >= (uint32_t)gr && f < (uint32_t)gr + 25) {
            Mirror *m = Get(S.backBuffer);
            if (m) {
                static std::vector<uint8_t> px;
                px.resize((size_t)m->desc.width * m->desc.height * 4);
                bool ok = ReadImpl(READ_BACKBUFFER, S.backBuffer, px.data(), m->desc.width, m->desc.height);
                fprintf(stderr, "deburn3: webgpu: diagnostic: TESTGREAD frame %u: %s\n", f, ok ? "ok" : "failed");
            }
        }
        if (fs >= 0 && f >= (uint32_t)fs && f < (uint32_t)fs + 25) {
            static std::vector<uint8_t> blob(3646000, 0x5A);
            char name[64];
            snprintf(name, sizeof name, "testfs_%u.bin", f);
            if (FILE *fp = fopen(name, "wb")) {
                fwrite(blob.data(), 1, blob.size(), fp);
                fclose(fp);
            }
            fprintf(stderr, "deburn3: webgpu: diagnostic: TESTFS frame %u: wrote %s\n", f, name);
        }
    }
    // pace the game with the animation frames (a hidden tab pauses here until it is shown again). (wb8) A futex wait
    // the render thread's present wakes at once (DoPresent: emscripten_futex_wake), not a sleep loop.
    uint32_t ahead = FramesAhead();
    while (Alive()) {
        uint32_t done = S.sh->framesDone.load(std::memory_order_acquire);
        if (S.sh->framesQueued.load(std::memory_order_acquire) - done <= ahead)
            break;
        emscripten_futex_wait((volatile void *)&S.sh->framesDone, done, 50.0);
    }
    if (G.on > 0) {
        double now = emscripten_get_now();
        if (G.lastEnd > 0)
            G.pace.push_back((float)(now - profIn));
        G.lastEnd = now;
        if (G.pace.size() >= 120 && G.frame.size() == G.pace.size())
            GProfLine();
        else if (G.pace.size() >= 120) {   // unequal (first frame): start the window again
            G.frame.clear(); G.pace.clear(); G.rec.clear(); G.ring.clear(); G.disc.clear(); G.block.clear();
            G.blanks.clear();
        }
    }
}

// ---- read-backs: the render thread fills the buffer and sets the flag ----
bool WaitDone(std::atomic<int> &done)
{
    for (int i = 0; i < 20000; i++) {   // 10 s
        int v = done.load(std::memory_order_acquire);
        if (v)
            return v > 0;
        if (!Alive())
            return false;
        SleepUs(500);
    }
    fprintf(stderr, "deburn3: webgpu: a read-back timed out\n");
    return false;
}

bool ReadImpl(uint32_t kind, Texture t, void *out, uint32_t width, uint32_t height)
{
    Mirror *m = Get(t);
    if (!m || width == 0 || height == 0)
        return false;
    if (kind != READ_OUTPUT && (width != m->desc.width || height != m->desc.height || m->desc.format != FMT_BGRA8))
        return false;
    std::atomic<int> done(0);
    uint8_t *p = Begin(CMD_READ, sizeof(ReadPayload));
    if (!p)
        return false;
    ReadPayload *r = (ReadPayload *)p;
    memset(r, 0, sizeof *r);
    r->kind = kind;
    r->handle = t;
    r->width = width;
    r->height = height;
    FillPostSettings(&r->fxaa, &r->sharpen, &r->ssaa, &r->aspect, r->overlay);
    r->dest = out;
    r->done = &done;
    Commit();
    return WaitDone(done);
}

bool ReadBackBufferImpl(void *out, uint32_t width, uint32_t height)
{
    return ReadImpl(READ_BACKBUFFER, S.backBuffer, out, width, height);
}

bool ReadTextureImpl(Texture t, void *out, uint32_t width, uint32_t height)
{
    return ReadImpl(READ_TEXTURE, t, out, width, height);
}

bool ReadOutputImpl(void *out, uint32_t w, uint32_t h) { return ReadImpl(READ_OUTPUT, S.backBuffer, out, w, h); }

void CopyToLayerImpl(Texture src, Texture dst, uint32_t layer)
{
    if (!Get(src) || !Get(dst))
        return;
    if (uint8_t *p = Begin(CMD_COPY_LAYER, sizeof(CopyLayerPayload))) {
        CopyLayerPayload *c = (CopyLayerPayload *)p;
        c->src = src;
        c->dst = dst;
        c->layer = layer;
        c->pad = 0;
        Commit();
    }
}

// ---- occlusion queries ----
void BeginQueryImpl(uint32_t slot)
{
    S.sh->queryReady[slot].store(0, std::memory_order_release);
    if (uint8_t *p = Begin(CMD_BEGIN_QUERY, sizeof(HandlePayload))) {
        ((HandlePayload *)p)->handle = slot;
        Commit();
    }
}

void EndQueryImpl(uint32_t slot)
{
    if (uint8_t *p = Begin(CMD_END_QUERY, sizeof(HandlePayload))) {
        ((HandlePayload *)p)->handle = slot;
        Commit();
    }
}

int QueryResultImpl(uint32_t slot, uint64_t *samples)
{
    if (!S.sh->queryReady[slot].load(std::memory_order_acquire))
        return 0;
    *samples = S.sh->queryResult[slot].load(std::memory_order_relaxed);
    return 1;
}

// ---- display ----
// A browser canvas is always vsynced by the compositor: the setting has no effect
void SetVsyncImpl(bool) {}

void RescaleTargetsImpl()
{
    float kx = RenderScaleX(), ky = RenderScaleY();
    for (uint32_t t = 1; t < S.tex.size(); t++) {
        Mirror &m = S.tex[t];
        if (m.live && (m.base.flags & (TEX_RENDER_TARGET | TEX_DEPTH)) && !(m.base.flags & TEX_NOSCALE)) {
            m.desc.width = ScaleBy(m.base.width, kx);
            m.desc.height = ScaleBy(m.base.height, ky);
        }
    }
    if (uint8_t *p = Begin(CMD_RESCALE, sizeof(RescalePayload))) {
        ((RescalePayload *)p)->kx = kx;
        ((RescalePayload *)p)->ky = ky;
        Commit();
    }
}

// The output's size: the canvas's, in pixels (the page sets it with b3_wgpu_set_output_size; the render thread
// writes back what the surface really has)
bool OutputSizeImpl(uint32_t *w, uint32_t *h)
{
    uint32_t ow = S.sh->outW.load(std::memory_order_relaxed), oh = S.sh->outH.load(std::memory_order_relaxed);
    if (!ow || !oh)
        return false;
    *w = ow;
    *h = oh;
    return true;
}

// ---- start-up / shut-down ----
void *RenderThreadMain(void *arg)
{
    RenderThreadEntry((Shared *)arg);
    // the adapter / device requests resolve on this thread's event loop: keep the thread alive for it
    emscripten_exit_with_live_runtime();
    return NULL;
}

bool InitImpl(const InitDesc &desc)
{
    S = State();
    S.tex.resize(1);   // handle 0 = none
    Shared *sh = new Shared();
    uint32_t ringMb = 32;
    if (const char *e = getenv("B3_WEBGPU_RING_MB"))
        ringMb = (uint32_t)atoi(e) < 8 ? 8 : (uint32_t)atoi(e) > 256 ? 256 : (uint32_t)atoi(e);
    uint32_t ringBytes = 1;
    while (ringBytes < (ringMb << 20))
        ringBytes <<= 1;
    sh->ring.base = (uint8_t *)malloc(ringBytes);
    if (!sh->ring.base) {
        fprintf(stderr, "deburn3: webgpu: cannot allocate the %u byte command ring\n", ringBytes);
        return false;
    }
    sh->ring.size = ringBytes;
    sh->ring.head.store(0);
    sh->ring.tail.store(0);
    sh->ringBytes = ringBytes;
    const char *canvas = getenv("B3_WEBGPU_CANVAS");
    snprintf(sh->canvas, sizeof sh->canvas, "%s", canvas && *canvas ? canvas : "#canvas");
    uint32_t ow = s_preOutW.load(), oh = s_preOutH.load();
    sh->outW.store(ow ? ow : (desc.windowW ? desc.windowW : desc.width * 2));
    sh->outH.store(oh ? oh : (desc.windowH ? desc.windowH : desc.height * 2));
    S.sh = sh;
    g_shared = sh;

    pthread_attr_t attr;
    pthread_attr_init(&attr);
    const char *noTransfer = getenv("B3_WEBGPU_NO_TRANSFER");   // the page transferred the canvas itself
    if (!(noTransfer && *noTransfer == '1'))
        emscripten_pthread_attr_settransferredcanvases(&attr, sh->canvas);
    if (pthread_create(&S.thread, &attr, RenderThreadMain, sh) != 0) {
        fprintf(stderr, "deburn3: webgpu: cannot start the render thread\n");
        return false;
    }
    pthread_attr_destroy(&attr);
    // wait for the device (a promise on the render thread's event loop; the page's main thread must be free to start
    // the worker: PROXY_TO_PTHREAD, docs/research/pc-port-web.md)
    for (int i = 0; i < 6000 && sh->state.load(std::memory_order_acquire) == 0; i++)   // 30 s
        SleepUs(5000);
    if (sh->state.load(std::memory_order_acquire) != 1) {
        fprintf(stderr, "deburn3: webgpu: no device (state %d)\n", sh->state.load());
        sh->quit.store(1);
        return false;
    }
    TextureDesc bb = {desc.width, desc.height, 1, FMT_BGRA8, TEX_SAMPLED | TEX_RENDER_TARGET};
    S.backBuffer = CreateTextureImpl(bb);
    S.rtColor = S.backBuffer;
    if (uint8_t *p = Begin(CMD_SET_RT, sizeof(SetRtPayload))) {
        ((SetRtPayload *)p)->color = S.backBuffer;
        ((SetRtPayload *)p)->depth = 0;
        Commit();
    }
    fprintf(stderr, "deburn3: webgpu: device ready, BC textures %s, ring %u MB\n", sh->hasBC ? "native" : "decoded on the CPU",
            ringBytes >> 20);
    return true;
}

void ShutdownImpl()
{
    if (!S.sh)
        return;
    if (uint8_t *p = Begin(CMD_QUIT, 8)) {
        (void)p;
        Commit();
    }
    S.sh->quit.store(1, std::memory_order_release);
}

} // namespace
} // namespace webgpu

// The page sets the canvas's size in pixels (its CSS size times devicePixelRatio) with this, from any thread:
//   Module._b3_wgpu_set_output_size(w, h)   (export it: -sEXPORTED_FUNCTIONS=_b3_wgpu_set_output_size, _main)
extern "C" EMSCRIPTEN_KEEPALIVE void b3_wgpu_set_output_size(uint32_t w, uint32_t h)
{
    webgpu::s_preOutW.store(w);
    webgpu::s_preOutH.store(h);
    if (webgpu::g_shared) {
        webgpu::g_shared->outW.store(w);
        webgpu::g_shared->outH.store(h);
    }
}

// (wb7) Frames the render thread has executed (its CMD_PRESENTs), for the page and the freeze test
// (tools/webfreeze.py: the canvas stops changing while this keeps counting = a presentation freeze)
extern "C" EMSCRIPTEN_KEEPALIVE uint32_t b3_wgpu_frames()
{
    return webgpu::g_shared ? webgpu::g_shared->framesDone.load(std::memory_order_acquire) : 0;
}

// (wb8) port/xd3d/device.cpp: true while this backend paces the game (its frame limiter is skipped then)
extern "C" int b3_wgpu_paces(void) { return webgpu::PacedNow() ? 1 : 0; }

const Backend kWebGpuBackend = {
    "webgpu", webgpu::InitImpl, webgpu::ShutdownImpl, webgpu::CreateTextureImpl, webgpu::DestroyTextureImpl,
    webgpu::UploadImpl, webgpu::BackBufferImpl, webgpu::CreateShaderImpl, webgpu::SetRenderTargetImpl,
    webgpu::ClearImpl, webgpu::DrawImpl, webgpu::PresentImpl, webgpu::ReadBackBufferImpl, webgpu::ReadTextureImpl,
    webgpu::BeginQueryImpl, webgpu::EndQueryImpl, webgpu::QueryResultImpl, webgpu::SetVsyncImpl,
    webgpu::RescaleTargetsImpl, webgpu::OutputSizeImpl, webgpu::ReadOutputImpl, webgpu::CopyToLayerImpl, LANG_WGSL,
};

} // namespace gfx
