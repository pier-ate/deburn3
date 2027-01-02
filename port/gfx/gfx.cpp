// PC port: backend selection and the shared helpers of the graphics interface (port/gfx/gfx.h).
#include "gfx.h"

#include <port/settings.h>
#include <port/window.h>

#include <chrono>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace gfx {

static const Backend *s_backend = &kHeadlessBackend;
static float s_scaleX = 1.0f, s_scaleY = 1.0f, s_aspect = 4.0f / 3.0f;
static InitDesc s_desc;

bool WidescreenRequested() { return PortSettingsGet().widescreen != WIDE_OFF; }

float RenderScaleX() { return s_scaleX; }
float RenderScaleY() { return s_scaleY; }

static uint32_t ScaleBy(uint32_t n, float k)
{
    if (k == 1.0f)
        return n;
    uint32_t v = (uint32_t)((float)n * k + 0.5f);
    return v ? v : 1;
}
uint32_t ScaledW(uint32_t n) { return ScaleBy(n, s_scaleX); }
uint32_t ScaledH(uint32_t n) { return ScaleBy(n, s_scaleY); }
float DisplayAspect() { return s_aspect; }

// gfx.h "Internal resolution and widescreen": the output resolution (0 x 0 = Native: follow the output), the last
// output size seen, a fixed factor in force (0 = none) and the widescreen flag
static int s_resW, s_resH;
static uint32_t s_outW, s_outH;
static float s_fixed;
static int s_wide;   // a PortWidescreen

int WidescreenMode() { return s_wide; }

// Widescreen Fill's picture shape: the output's (the chosen resolution, else the window / the desktop in fullscreen),
// never narrower than 16:9 (a narrower output gets the 16:9 picture letterboxed, as On) nor wider than 4:1
static const float kFillMin = 16.0f / 9.0f, kFillMax = 4.0f;
static float FillAspect(uint32_t ow, uint32_t oh)
{
    float a = ow && oh ? (float)ow / (float)oh : kFillMin;
    return a < kFillMin ? kFillMin : a > kFillMax ? kFillMax : a;
}

float FixedScale() { return s_fixed; }
uint32_t PictureW() { return ScaledW(s_desc.width); }
uint32_t PictureH() { return ScaledH(s_desc.height); }

bool ReadOutput(void *out, uint32_t w, uint32_t h)
{
    return s_backend->readOutput && s_backend->readOutput(out, w, h);
}

bool OutputSize(uint32_t *w, uint32_t *h)
{
    *w = *h = 0;
    return s_backend->outputSize && s_backend->outputSize(w, h) && *w && *h;
}

// $B3_RES_SCALE, else $B3_RES_HEIGHT (pixels / the game's height), else 1 in a scripted run without a settings file
// (unattended screenshots and the tools that read them stay at 640x480), else 0: the resolution setting decides
static float FixedScaleFromEnvironment(const InitDesc &desc)
{
    float scale;
    if (const char *e = getenv("B3_RES_SCALE"))
        scale = (float)atof(e);
    else if (const char *h = getenv("B3_RES_HEIGHT"))
        scale = desc.height ? (float)atof(h) / (float)desc.height : 1.0f;
    else
        return PortRunScripted() && !PortSettingsPath() ? 1.0f : 0.0f;
    if (!(scale >= 1.0f))
        scale = 1.0f;
    if (scale > 8.0f)
        scale = 8.0f;
    return scale;
}

// Supersampling (gfx.h SetAntiAlias): the factor asked for, and the one in force after the size limit
static int s_ssaaWant = 1, s_ssaa = 1;
static const float kMaxTargetSide = 8192.0f;
static int SsaaForMode(int mode) { return mode == AA_SSAA9 ? 3 : mode == AA_SSAA4 ? 2 : 1; }
int SupersampleFactor() { return s_ssaa; }

// The performance overlay's text (pc-port.md "Performance overlay levels"). port/xd3d/device.cpp measures and sets
// the full reading, "<fps> FPS  <ms> MS  WORK <ms> MS" (or "-- FPS" before the first half second); what is shown
// follows the setting: PERF_FPS the frame rate alone, PERF_FULL the rate, the mean frame time and WORK.
static char s_overlay[128], s_overlayShown[128];
void SetOverlayText(const char *text)
{
    snprintf(s_overlay, sizeof s_overlay, "%s", text ? text : "");
}
const char *OverlayText()
{
    int level = PortSettingsGet().perfOverlay;
    float fps, ms, work;
    if (!s_overlay[0] || level == PERF_OFF)
        return "";
    if (sscanf(s_overlay, "%f FPS %f MS WORK %f", &fps, &ms, &work) != 3)
        return level == PERF_FPS ? "-- FPS" : s_overlay;
    if (level == PERF_FPS)
        snprintf(s_overlayShown, sizeof s_overlayShown, "%.0f FPS", fps);
    else
        snprintf(s_overlayShown, sizeof s_overlayShown, "%.0f FPS  %.1f MS  WORK %.1f", fps, ms, work);
    return s_overlayShown;
}

static void ComputeScalesFit();

// The scales and the shape the picture is shown at: the fit, times the supersampling factor
static void ComputeScales()
{
    ComputeScalesFit();
    s_ssaa = s_ssaaWant;
    while (s_ssaa > 1 && ((float)s_desc.width * s_scaleX * (float)s_ssaa > kMaxTargetSide ||
                          (float)s_desc.height * s_scaleY * (float)s_ssaa > kMaxTargetSide))
        s_ssaa--;
    s_scaleX *= (float)s_ssaa;
    s_scaleY *= (float)s_ssaa;
}

static void ComputeScalesFit()
{
    bool four3 = s_desc.width * 3 == s_desc.height * 4;
    float native = s_desc.height ? (float)s_desc.width / (float)s_desc.height : 4.0f / 3.0f;
    uint32_t ow = s_resW > 0 ? (uint32_t)s_resW : s_outW, oh = s_resW > 0 ? (uint32_t)s_resH : s_outH;
    s_aspect = native;
    if (s_wide && four3)
        // anamorphic widescreen: the game's 640x480 holds a 16:9 picture, or (Fill) one of the output's shape
        s_aspect = s_wide == WIDE_FILL ? FillAspect(ow, oh) : 16.0f / 9.0f;
    if (s_fixed > 0.0f) {
        s_scaleX = s_scaleY = s_fixed;
        s_scaleX *= s_aspect / native;   // square pixels
        return;
    }
    // the picture fitted by its shape into the output: full height, or full width with bars above and below
    if (!ow || !oh) {
        ow = s_desc.width * 2;
        oh = s_desc.height * 2;
    }
    float fh = (float)oh, fw = floorf(fh * s_aspect + 0.5f);
    if (fw > (float)ow) {
        fw = (float)ow;
        fh = floorf(fw / s_aspect + 0.5f);
    }
    s_scaleX = fw / (float)s_desc.width;
    s_scaleY = fh / (float)s_desc.height;
    if (s_scaleX < 0.25f) s_scaleX = 0.25f;
    if (s_scaleY < 0.25f) s_scaleY = 0.25f;
}

// Re-sizes the render targets if the scales or the shape changed
static void Recompute()
{
    float oldX = s_scaleX, oldY = s_scaleY, oldA = s_aspect;
    ComputeScales();
    if (oldX == s_scaleX && oldY == s_scaleY && oldA == s_aspect)
        return;
    s_backend->rescaleTargets();
    uint32_t ow, oh;
    OutputSize(&ow, &oh);
    fprintf(stderr, "deburn3: graphics: internal resolution %ux%u (x%g, x%g%s), shown at %.3f:1 in %ux%u\n",
            ScaledW(s_desc.width), ScaledH(s_desc.height), s_scaleX, s_scaleY,
            s_ssaa == 3 ? ", supersampled 3x3" : s_ssaa == 2 ? ", supersampled 2x2" : "", s_aspect, ow, oh);
}

void SetAntiAlias(int mode)
{
    s_ssaaWant = SsaaForMode(mode);
    if (s_backend == &kHeadlessBackend || !s_backend->rescaleTargets)
        return;
    Recompute();
}

void SetDisplay(int resW, int resH, int widescreen, bool resolutionChanged)
{
    if (s_backend == &kHeadlessBackend || !s_backend->rescaleTargets)
        return;   // headless keeps 1 x 1 (its pictures are never shown)
    if (resolutionChanged)
        s_fixed = 0.0f;   // a resolution chosen in the menu ends $B3_RES_SCALE's fixed factor
    s_resW = resW > 0 ? resW : 0;
    s_resH = resW > 0 ? resH : 0;
    s_wide = widescreen;
    OutputSize(&s_outW, &s_outH);
    Recompute();
}

// After each Present: in Native, a window resize or a fullscreen toggle re-fits the picture to the new output; with
// Widescreen Fill under a fixed factor the picture's shape still follows the window's
static void Refit()
{
    if (s_backend == &kHeadlessBackend || !s_backend->rescaleTargets || s_resW > 0)
        return;
    if (s_fixed > 0.0f && s_wide != WIDE_FILL)
        return;
    uint32_t w, h;
    if (!OutputSize(&w, &h) || (w == s_outW && h == s_outH))
        return;
    s_outW = w;
    s_outH = h;
    Recompute();
}

void SetVsync(bool on)
{
    if (s_backend->setVsync)
        s_backend->setVsync(on);
}

// The renderer asked for: `--renderer NAME` or `--renderer=NAME` on the command line, else $B3_GFX; NULL if neither
static const char *RequestedRenderer()
{
#ifdef _WIN32
    static const char kFlag[] = "--renderer";
    const size_t n = sizeof kFlag - 1;
    for (int i = 1; i < __argc; i++) {
        const char *a = __argv[i];
        if (strncmp(a, kFlag, n))
            continue;
        if (a[n] == '=')
            return a + n + 1;
        if (!a[n])
            return i + 1 < __argc ? __argv[i + 1] : "";
    }
#endif
    const char *e = getenv("B3_GFX");
    return e && *e ? e : NULL;
}

static bool s_vulkanFailed;   // Vulkan was tried and did not start

// Starts a backend. $B3_GFX_FAIL=<name>, a test aid: that one does not start
static bool StartBackend(const Backend *b, const InitDesc &desc)
{
    s_backend = b;
    const char *fail = getenv("B3_GFX_FAIL");
    bool ok = !(fail && !strcmp(fail, b->name)) && b->init(desc);
    if (!ok && !strcmp(b->name, "vulkan"))
        s_vulkanFailed = true;
    return ok;
}

bool Init(const InitDesc &descIn)
{
    InitDesc desc = descIn;
    s_desc = desc;
    s_scaleX = s_scaleY = 1.0f;
    s_aspect = desc.height ? (float)desc.width / (float)desc.height : 4.0f / 3.0f;
    const char *want = RequestedRenderer();
    const Backend *fallback = NULL;   // tried when the first choice does not start
    if (want && !strcmp(want, "headless")) {
        s_backend = &kHeadlessBackend;
    } else {
#ifdef B3_WEBGPU
        s_backend = &kWebGpuBackend;   // the browser build: port/gfx/webgpu (docs/research/pc-port-web.md)
#else
        s_backend = &kVulkanBackend;
#if defined(_WIN32) && !defined(PORT_LINUX)
        if (want && !strcmp(want, "d3d11")) {
            s_backend = &kD3D11Backend;
        } else if (!want || strcmp(want, "vulkan")) {
            if (want)
                fprintf(stderr, "deburn3: '%s' is not a renderer (vulkan, d3d11, headless): using vulkan\n", want);
            fallback = &kD3D11Backend;   // no renderer was chosen
            // the setting: when that one does not start, the other, or nobody could change the setting back
            if (!want && PortSettingsGet().renderer == RENDERER_D3D11) {
                s_backend = &kD3D11Backend;
                fallback = &kVulkanBackend;
            }
        }
#endif
#endif
        const PortSettings &st = PortSettingsGet();
        s_fixed = FixedScaleFromEnvironment(desc);
        s_wide = st.widescreen;
        s_ssaaWant = SsaaForMode(st.antiAlias);
        s_resW = st.resWidth > 0 ? st.resWidth : 0;
        s_resH = st.resWidth > 0 ? st.resHeight : 0;
        // the window: the chosen resolution, else (Native, a fixed factor) twice the game's height at the picture's
        // shape, as before (the window code clamps it to the desktop); Native then follows what the window became
        ComputeScales();
        if (s_resW > 0 && s_fixed == 0.0f) {
            desc.windowW = (uint32_t)s_resW;
            desc.windowH = (uint32_t)s_resH;
        } else {
            desc.windowH = desc.height * 2;
            desc.windowW = (uint32_t)((float)desc.windowH * s_aspect + 0.5f);
        }
        s_outW = desc.windowW;
        s_outH = desc.windowH;
        ComputeScales();
    }
    bool started = StartBackend(s_backend, desc);
    if (!started && fallback) {
        fprintf(stderr, "deburn3: the %s backend did not start; trying %s\n", s_backend->name, fallback->name);
#if defined(_WIN32) && !defined(B3_WEBGPU) && !defined(PORT_LINUX)
        if (fallback == &kVulkanBackend)
            PortWindowDestroy();   // Direct3D's window, if it came that far, is not one for Vulkan
#endif
        started = StartBackend(fallback, desc);
    }
    if (started) {
        Refit();
        fprintf(stderr, "deburn3: graphics backend: %s, internal resolution %ux%u (x%g, x%g), shown at %.3f:1\n",
                s_backend->name, ScaledW(desc.width), ScaledH(desc.height), s_scaleX, s_scaleY, s_aspect);
        return true;
    }
    if (s_backend != &kHeadlessBackend) {
        fprintf(stderr, "deburn3: the %s backend did not start; running headless\n", s_backend->name);
        s_backend = &kHeadlessBackend;
        s_scaleX = s_scaleY = 1.0f;
        return s_backend->init(desc);
    }
    return false;
}

void Shutdown() { s_backend->shutdown(); }
const char *BackendName() { return s_backend->name; }
bool IsHeadless() { return s_backend == &kHeadlessBackend; }

bool RendererNeedsRestart(int renderer)
{
    if (renderer == RENDERER_D3D11)
        return strcmp(s_backend->name, "d3d11") != 0;
    if (renderer == RENDERER_AUTO && s_vulkanFailed)
        return false;   // Auto ends at what runs now
    return strcmp(s_backend->name, "vulkan") != 0;
}
Texture CreateTexture(const TextureDesc &d)
{
    PerfScope ps(PERF_TEX_CREATE);
    return s_backend->createTexture(d);
}
void DestroyTexture(Texture t) { if (t) s_backend->destroyTexture(t); }
void UploadTexture(Texture t, uint32_t level, uint32_t layer, const void *data, uint32_t rowBytes)
{
    if (t)
        s_backend->uploadTexture(t, level, layer, data, rowBytes);
}
Texture BackBuffer() { return s_backend->backBuffer(); }
ShaderLang ShaderLanguage() { return (ShaderLang)s_backend->shaderLang; }
Shader CreateShader(ShaderStage stage, const char *hlsl)
{
    Shader s = s_backend->createShader(stage, hlsl);
    // $B3_SHADERLOG=1: write each shader's source as gfxshader_<handle>.hlsl in the working directory (the draw log
    // names the handles)
    static int s_log = getenv("B3_SHADERLOG") ? 1 : 0;
    if (s_log) {
        char name[64];
        snprintf(name, sizeof name, "gfxshader_%u_%s.%s", (unsigned)s, stage == STAGE_VERTEX ? "vs" : "ps",
                 s_backend->shaderLang == LANG_WGSL ? "wgsl" : "hlsl");
        if (FILE *f = fopen(name, "wb")) {
            fwrite(hlsl, 1, strlen(hlsl), f);
            fclose(f);
        }
    }
    return s;
}
void SetRenderTarget(Texture color, Texture depth) { s_backend->setRenderTarget(color, depth); }
void Clear(uint32_t flags, const Rect &rect, uint32_t argb, float depth, uint8_t stencil)
{
    s_backend->clear(flags, rect, argb, depth, stencil);
}
void Draw(const DrawCall &call) { s_backend->draw(call); }
// ---- frame trace ----
static const char *kPerfNames[PERF_COUNT] = {"shader_compile", "shader_load", "pipeline", "tex_create",
                                             "tex_upload", "tex_hash", "present"};
static int s_perfOn = -1;   // -1 = not decided yet
static FILE *s_perfFile;
static double s_perfMs[PERF_COUNT], s_perfLast, s_hitchMs = 50.0;
static uint32_t s_perfN[PERF_COUNT], s_perfPresents;
static uint64_t s_perfBytes[PERF_COUNT];

double PerfNowMs()
{
    using namespace std::chrono;
    static const steady_clock::time_point t0 = steady_clock::now();
    return duration<double, std::milli>(steady_clock::now() - t0).count();
}

bool PerfEnabled()
{
    if (s_perfOn < 0) {
        const char *path = getenv("B3_FRAMETRACE");
        s_perfOn = 0;
        if (path && *path && (s_perfFile = fopen(path, "w")) != NULL) {
            s_perfOn = 1;
            if (const char *h = getenv("B3_HITCHMS"))
                s_hitchMs = atof(h);
            fprintf(s_perfFile, "present,t_ms,dt_ms,other_ms");
            for (int i = 0; i < PERF_COUNT; i++)
                fprintf(s_perfFile, ",%s_ms,%s_n", kPerfNames[i], kPerfNames[i]);
            fprintf(s_perfFile, ",tex_upload_kb,gpu_ms\n");
            s_perfLast = PerfNowMs();
        }
    }
    return s_perfOn > 0;
}

static double s_gpuMs = -1.0;
void PerfGpuFrame(double ms) { s_gpuMs = ms; }

static double s_perfScoped;   // total time of every finished scope (nesting: an outer scope subtracts its inner ones)

PerfScope::PerfScope(PerfCounter counter, uint64_t b) : c(counter), t0(-1.0), child0(0.0), bytes(b)
{
    if (PerfEnabled()) {
        t0 = PerfNowMs();
        child0 = s_perfScoped;
    }
}

PerfScope::~PerfScope()
{
    if (t0 < 0.0)
        return;
    double all = PerfNowMs() - t0, inner = s_perfScoped - child0;
    s_perfMs[c] += all - inner;
    s_perfN[c]++;
    s_perfBytes[c] += bytes;
    s_perfScoped = child0 + all;
}

// One row per present: the time since the previous present's end, split into the counters and the rest (the game's
// update and draw submission, its own file loading included).
static void PerfPresentDone()
{
    double now = PerfNowMs(), dt = now - s_perfLast, sum = 0.0;
    s_perfLast = now;
    for (int i = 0; i < PERF_COUNT; i++)   // the scopes do not nest
        sum += s_perfMs[i];
    fprintf(s_perfFile, "%u,%.2f,%.2f,%.2f", s_perfPresents, now, dt, dt - sum);
    for (int i = 0; i < PERF_COUNT; i++)
        fprintf(s_perfFile, ",%.2f,%u", s_perfMs[i], s_perfN[i]);
    fprintf(s_perfFile, ",%llu,%.2f\n", (unsigned long long)(s_perfBytes[PERF_TEX_UPLOAD] / 1024), s_gpuMs);
    s_gpuMs = -1.0;
    if (dt >= s_hitchMs && s_perfPresents > 0) {
        fprintf(stderr, "deburn3: hitch: present %u took %.1f ms:", s_perfPresents, dt);
        for (int i = 0; i < PERF_COUNT; i++)
            if (s_perfMs[i] >= 0.5)
                fprintf(stderr, " %s %.1f ms (%u)", kPerfNames[i], s_perfMs[i], s_perfN[i]);
        fprintf(stderr, ", rest %.1f ms\n", dt - sum);
    }
    if ((s_perfPresents & 63) == 0)
        fflush(s_perfFile);
    s_perfPresents++;
    memset(s_perfMs, 0, sizeof s_perfMs);
    memset(s_perfN, 0, sizeof s_perfN);
    memset(s_perfBytes, 0, sizeof s_perfBytes);
}

void Present()
{
    {
        PerfScope ps(PERF_PRESENT);
        s_backend->present();
    }
    Refit();
    if (PerfEnabled())
        PerfPresentDone();
}
bool ReadBackBuffer(void *out, uint32_t w, uint32_t h) { return s_backend->readBackBuffer(out, w, h); }
bool ReadTexture(Texture t, void *out, uint32_t w, uint32_t h)
{
    return s_backend->readTexture && s_backend->readTexture(t, out, w, h);
}
void CopyToLayer(Texture src, Texture dst, uint32_t layer)
{
    if (s_backend->copyToLayer && src && dst)
        s_backend->copyToLayer(src, dst, layer);
}
void BeginQuery(uint32_t slot)
{
    if (s_backend->beginQuery && slot < kMaxQueries)
        s_backend->beginQuery(slot);
}
void EndQuery(uint32_t slot)
{
    if (s_backend->endQuery && slot < kMaxQueries)
        s_backend->endQuery(slot);
}
int QueryResult(uint32_t slot, uint64_t *samples)
{
    return s_backend->queryResult && slot < kMaxQueries ? s_backend->queryResult(slot, samples) : -1;
}

// ---- PNG (stored deflate blocks: no compression library needed) ----
static uint32_t Crc(const uint8_t *p, size_t n, uint32_t crc = 0)
{
    static uint32_t table[256];
    if (!table[1]) {
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t c = i;
            for (int k = 0; k < 8; k++)
                c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
        }
    }
    crc = ~crc;
    for (size_t i = 0; i < n; i++)
        crc = table[(crc ^ p[i]) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

static void Be32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v;
}

static void Chunk(FILE *f, const char *type, const uint8_t *data, uint32_t n)
{
    uint8_t hdr[8];
    Be32(hdr, n);
    memcpy(hdr + 4, type, 4);
    fwrite(hdr, 1, 8, f);
    if (n)
        fwrite(data, 1, n, f);
    uint32_t crc = Crc((const uint8_t *)type, 4);
    crc = Crc(data, n, crc);
    uint8_t c[4];
    Be32(c, crc);
    fwrite(c, 1, 4, f);
}

bool WritePng(const char *path, const void *bgra, uint32_t w, uint32_t h)
{
    FILE *f = fopen(path, "wb");
    if (!f)
        return false;
    static const uint8_t sig[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    fwrite(sig, 1, 8, f);
    uint8_t ihdr[13];
    Be32(ihdr, w);
    Be32(ihdr + 4, h);
    ihdr[8] = 8; ihdr[9] = 2; ihdr[10] = 0; ihdr[11] = 0; ihdr[12] = 0;   // 8-bit RGB
    Chunk(f, "IHDR", ihdr, 13);
    // raw scanlines: filter byte 0 + RGB
    size_t rowBytes = 1 + (size_t)w * 3, raw = rowBytes * h;
    uint8_t *img = (uint8_t *)malloc(raw);
    const uint8_t *src = (const uint8_t *)bgra;
    for (uint32_t y = 0; y < h; y++) {
        uint8_t *d = img + y * rowBytes;
        *d++ = 0;
        for (uint32_t x = 0; x < w; x++, src += 4) {
            *d++ = src[2]; *d++ = src[1]; *d++ = src[0];
        }
    }
    // zlib stream of stored blocks (65535 bytes max each) + adler32
    size_t blocks = (raw + 65534) / 65535;
    size_t zlen = 2 + raw + blocks * 5 + 4;
    uint8_t *z = (uint8_t *)malloc(zlen), *q = z;
    *q++ = 0x78; *q++ = 0x01;
    uint32_t a = 1, b = 0;
    for (size_t off = 0; off < raw;) {
        size_t n = raw - off > 65535 ? 65535 : raw - off;
        *q++ = off + n == raw ? 1 : 0;
        *q++ = (uint8_t)n; *q++ = (uint8_t)(n >> 8); *q++ = (uint8_t)~n; *q++ = (uint8_t)(~n >> 8);
        memcpy(q, img + off, n);
        for (size_t i = 0; i < n; i++) {
            a = (a + img[off + i]) % 65521;
            b = (b + a) % 65521;
        }
        q += n;
        off += n;
    }
    Be32(q, (b << 16) | a);
    q += 4;
    Chunk(f, "IDAT", z, (uint32_t)(q - z));
    Chunk(f, "IEND", NULL, 0);
    free(z);
    free(img);
    fclose(f);
    return true;
}

} // namespace gfx
