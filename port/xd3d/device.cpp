// PC port: the Xbox Direct3D object and device: creation, render targets, Clear, Swap (port/xd3d/xd3d.h).
//
// The device starts the graphics backend (port/gfx: Vulkan, or headless with $B3_GFX=headless). Swap presents
// the frame; $B3_SCREENSHOT=<n>[,<m>..] writes the back buffer of those frames to shot_<n>.png in the working
// directory and exits after the last one ($B3_FRAMES=<n> exits after n frames without a picture).
#include "xd3d.h"

#include <port/interp.h>
#include <port/settings.h>
#include <port/testscript.h>
#include <port/window.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <chrono>

#undef QueryPerformanceCounter   // xkernel.h maps the game's calls onto PortQueryPerformanceCounter (below)
#undef GetSystemTime             // and GetSystemTime onto PortGetSystemTime

XD3DState g_xd3d;

// D3D's globals live at their Xbox addresses (absolute symbols, tools/portdata.py; addresses of D3D__RenderState,
// D3D__TextureState and D3D__DirtyFlags from config/symbols.csv), shared with the game's names for them.
extern "C" D3DDevice *D3D__pDevice;   // 0x0035FB48 (the game reads it as g_pD3DDevice: src/render/lensflare.cpp)

// The device object: game code reads a few of D3D's private fields (the active resources at +0xF98, the
// render target +0x1A04, the back buffer +0x1A14, the push-buffer fence +0x1DC0), so it is the Xbox device
// context (zeroed .bss in the XBE) with those slots kept current.
extern "C" unsigned char D3D__DeviceContext[0x24A8];   // 0x0035D6A0 (up to D3D__pDevice)
#define s_device D3D__DeviceContext

void XSyncDeviceFields()
{
    *(D3DSurface **)(s_device + 0x1A04) = g_xd3d.renderTarget;
    *(D3DSurface **)(s_device + 0x1A14) = &g_xd3d.backBuffer;
}

uint32_t PortFrameNumber() { return g_xd3d.frame; }

// Vertical blanks: the Xbox's Swap waits D3DRS_PRESENTATIONINTERVAL (0x7F) blanks. The game's 30 Hz mode
// (CB3Game::UpdatePreSimulation 0x16EF0: split screen, and 1P with the HUD hidden: crash cameras, results) sets
// 0x80000002 (TWO_OR_IMMEDIATE) and simulates two 1/60 s steps per Swap (CFrameTimer::Update(2, 8)), so a Swap
// there is two blanks of time. Counting every Swap as one ran those scenes at 2x speed when paced.
static uint32_t s_vblanks;
uint32_t PortVblankNumber() { return s_vblanks; }

// (CRASH CAMERAS 60 Hz keeps these two blanks: interp.cpp presents an extra frame in the first, agent 48)
static unsigned BlanksPerSwap()
{
    switch (D3D__RenderState[0x7F] & 0x7FFFFFFF) {   // the interval, without the IMMEDIATE bit
    case 2: return 2;
    case 3: return 3;
    case 4: return 4;
    default: return 1;   // DEFAULT / ONE / IMMEDIATE
    }
}
unsigned PortBlanksPerSwap() { return BlanksPerSwap(); }

// Presents (pc-port.md "High refresh rate"): every Swap that reached the screen, the simulation's and the extra
// interpolated ones (port/render/interp.cpp).
static uint32_t s_presents;
uint32_t PortPresentNumber() { return s_presents; }

float XDepthScale()
{
    D3DSurface *z = g_xd3d.depthStencil;
    if (!z)
        return 16777215.0f;
    DWORD f = XFormatOf(z);
    return (f == XF_D16 || f == XF_LIN_D16 || f == XF_F16 || f == XF_LIN_F16) ? 65535.0f : 16777215.0f;
}

// The reserved constants the XDK's vertex-shader assembler appends its screen-space transform with
// (c[-38] scale, c[-37] offset = hardware registers 58 / 59), set by the Xbox's SetViewport.
void XUpdateViewportConstants() { XViewportConstants(g_xd3d.vsConstants[58], g_xd3d.vsConstants[59]); }
void XViewportConstants(float *scale, float *offset)
{
    const D3DVIEWPORT8 &vp = g_xd3d.viewport;
    float z = XDepthScale();
    scale[0] = vp.Width * 0.5f;
    scale[1] = -(float)vp.Height * 0.5f;
    scale[2] = z * (vp.MaxZ - vp.MinZ);
    scale[3] = 0.0f;
    offset[0] = vp.X + vp.Width * 0.5f + g_xd3d.screenOffsetX;
    offset[1] = vp.Y + vp.Height * 0.5f + g_xd3d.screenOffsetY;
    offset[2] = z * vp.MinZ;
    offset[3] = 0.0f;
}

// ---- Direct3D ----
static const struct { UINT w, h; } kModes[] = {{640, 480}, {720, 480}};
static const DWORD kModeFlags[] = {0x20, 0x120, 0x30, 0x130, 0x40, 0x140, 0x50, 0x150};
static const D3DFORMAT kModeFormats[] = {D3DFMT_LIN_A8R8G8B8, D3DFMT_LIN_X8R8G8B8, D3DFMT_LIN_R5G6B5,
                                         D3DFMT_LIN_X1R5G5B5};
static const UINT kModeCount = 2 * 8 * 4;

extern "C" void *WINAPI Direct3DCreate8(UINT) { return (void *)&g_xd3d; }
extern "C" void WINAPI Direct3D_SetPushBufferSize(DWORD, DWORD) {}  // the PC renderer has no Xbox push buffer
extern "C" UINT WINAPI Direct3D_GetAdapterModeCount(UINT) { return kModeCount; }
extern "C" HRESULT WINAPI Direct3D_EnumAdapterModes(UINT, UINT mode, D3DDISPLAYMODE *out)
{
    if (mode >= kModeCount)
        return E_FAIL;
    out->Width = kModes[mode / 32].w;
    out->Height = kModes[mode / 32].h;
    out->Flags = kModeFlags[(mode / 4) % 8];
    out->Format = kModeFormats[mode % 4];
    out->RefreshRate = 60;
    return S_OK;
}

extern "C" HRESULT WINAPI Direct3D_CreateDevice(UINT, DWORD, void *, DWORD, D3DPRESENT_PARAMETERS *pp,
                                                D3DDevice **out)
{
    g_xd3d.present = *pp;
    UINT w = pp->BackBufferWidth, h = pp->BackBufferHeight;
    DWORD pitch = (w * XBitsPerPixel(pp->BackBufferFormat) / 8 + 63) & ~63u;
    XSetPixelHeader(&g_xd3d.backBuffer, D3DCOMMON_TYPE_SURFACE | D3DCOMMON_D3DCREATED, w, h, 1, pp->BackBufferFormat,
                    XAllocMemory(pitch * h), pitch);
    g_xd3d.backBuffer.Parent = 0;
    D3DFORMAT zf = pp->EnableAutoDepthStencil ? pp->AutoDepthStencilFormat : D3DFMT_LIN_D24S8;
    DWORD zpitch = (w * XBitsPerPixel(zf) / 8 + 63) & ~63u;
    XSetPixelHeader(&g_xd3d.depthBuffer, D3DCOMMON_TYPE_SURFACE | D3DCOMMON_D3DCREATED, w, h, 1, zf,
                    XAllocMemory(zpitch * h), zpitch);
    g_xd3d.depthBuffer.Parent = 0;
    g_xd3d.renderTarget = &g_xd3d.backBuffer;
    g_xd3d.depthStencil = &g_xd3d.depthBuffer;
    g_xd3d.viewport.X = g_xd3d.viewport.Y = 0;
    g_xd3d.viewport.Width = w;
    g_xd3d.viewport.Height = h;
    g_xd3d.viewport.MinZ = 0.0f;
    g_xd3d.viewport.MaxZ = 1.0f;
    g_xd3d.vertexShaders.resize(1);
    g_xd3d.pixelShaders.resize(1);
    for (int i = 0; i < 16; i++) {
        g_xd3d.vertexData[i][0] = g_xd3d.vertexData[i][1] = g_xd3d.vertexData[i][2] = 0.0f;
        g_xd3d.vertexData[i][3] = 1.0f;
    }
    for (int k = 0; k < 4; k++)
        g_xd3d.vertexData[3][k] = 1.0f;   // diffuse: white
    for (int t = 0; t < 16; t++)
        for (int k = 0; k < 4; k++)
            g_xd3d.transforms[t].m[k][k] = 1.0f;
    XUpdateViewportConstants();
    D3D__pDevice = (D3DDevice *)s_device;
    XSyncDeviceFields();
    *out = (D3DDevice *)s_device;
    fprintf(stderr, "deburn3: D3D device %ux%u format 0x%X depth 0x%X multisample 0x%X flags 0x%X interval 0x%X\n", w, h,
            (unsigned)pp->BackBufferFormat, (unsigned)zf, (unsigned)pp->MultiSampleType, (unsigned)pp->Flags,
            (unsigned)pp->FullScreen_PresentationInterval);
    gfx::InitDesc d = {"deburn3", w, h};
    if (!gfx::Init(d)) {
        fprintf(stderr, "deburn3: no graphics backend\n");
        abort();
    }
    return S_OK;
}

extern "C" ULONG WINAPI D3DDevice_Release() { return 0; }

// ---- render targets and surfaces ----
extern "C" D3DSurface *WINAPI D3DDevice_GetRenderTarget2()
{
    D3DResource_AddRef(g_xd3d.renderTarget);
    return g_xd3d.renderTarget;
}
extern "C" HRESULT WINAPI D3DDevice_GetRenderTarget(D3DSurface **out)
{
    *out = D3DDevice_GetRenderTarget2();
    return S_OK;
}
extern "C" D3DSurface *WINAPI D3DDevice_GetDepthStencilSurface2()
{
    if (g_xd3d.depthStencil)
        D3DResource_AddRef(g_xd3d.depthStencil);
    return g_xd3d.depthStencil;
}
extern "C" HRESULT WINAPI D3DDevice_GetDepthStencilSurface(D3DSurface **out)
{
    *out = D3DDevice_GetDepthStencilSurface2();
    return *out ? S_OK : E_FAIL;
}
extern "C" D3DSurface *WINAPI D3DDevice_GetBackBuffer2(INT)
{
    D3DResource_AddRef(&g_xd3d.backBuffer);
    return &g_xd3d.backBuffer;
}
extern "C" void WINAPI D3DDevice_SetRenderTarget(D3DSurface *rt, D3DSurface *z)
{
    if (rt)
        g_xd3d.renderTarget = rt;
    g_xd3d.depthStencil = z;
    if (XDrawLogFrame())
        fprintf(stderr, "  set target rt@%08lX z@%08lX (back buffer @%08lX)\n",
                (unsigned long)(g_xd3d.renderTarget ? g_xd3d.renderTarget->Data : 0),
                (unsigned long)(z ? z->Data : 0), (unsigned long)g_xd3d.backBuffer.Data);
    // the Xbox resets the viewport to the whole new target, and the scissors with it: the race's blur passes
    // (render/viewrender.cpp 0x3F... SetScissors(1, ..) on the 160x120 targets) never clear theirs, and the composite
    // into the back buffer that follows was cut to 160x120 without this
    g_xd3d.scissorOn = false;
    g_xd3d.viewport.X = g_xd3d.viewport.Y = 0;
    g_xd3d.viewport.Width = XWidthOf(g_xd3d.renderTarget);
    g_xd3d.viewport.Height = XHeightOf(g_xd3d.renderTarget);
    g_xd3d.viewport.MinZ = 0.0f;
    g_xd3d.viewport.MaxZ = 1.0f;
    XUpdateViewportConstants();
    XSyncDeviceFields();
}
extern "C" void WINAPI D3DDevice_SetRenderTargetFast(D3DSurface *rt, D3DSurface *z, DWORD)
{
    D3DDevice_SetRenderTarget(rt, z);
}
extern "C" void WINAPI D3DDevice_SetTile(DWORD index, CONST D3DTILE *tile)
{
    if (index < 8) {
        if (tile)
            g_xd3d.tiles[index] = *tile;
        else
            memset(&g_xd3d.tiles[index], 0, sizeof(D3DTILE));
    }
}

static void BindTargets()
{
    gfx::Texture color = XRenderTargetFor(g_xd3d.renderTarget, false);
    gfx::Texture depth = g_xd3d.depthStencil ? XRenderTargetFor(g_xd3d.depthStencil, true) : 0;
    gfx::SetRenderTarget(color, depth);
}

extern "C" void WINAPI D3DDevice_Clear(DWORD count, CONST D3DRECT *rects, DWORD flags, D3DCOLOR color, float z,
                                       DWORD stencil)
{
    BindTargets();
    if (XDrawLogFrame())
        fprintf(stderr, "  clear flags %lX colour %08lX z %g rt@%08lX z@%08lX viewport %ld,%ld %ldx%ld z %g..%g\n",
                (unsigned long)flags, (unsigned long)color, z,
                (unsigned long)(g_xd3d.renderTarget ? g_xd3d.renderTarget->Data : 0),
                (unsigned long)(g_xd3d.depthStencil ? g_xd3d.depthStencil->Data : 0), (long)g_xd3d.viewport.X,
                (long)g_xd3d.viewport.Y, (long)g_xd3d.viewport.Width, (long)g_xd3d.viewport.Height,
                g_xd3d.viewport.MinZ, g_xd3d.viewport.MaxZ);
    // $B3_DEBUGCLEAR=<argb>: every depth clear also clears colour to that value (shows what a frame never covers)
    static const char *s_debugClear = getenv("B3_DEBUGCLEAR");
    if (s_debugClear && (flags & 1)) {
        flags |= 0xF0;
        color = (D3DCOLOR)strtoul(s_debugClear, NULL, 16);
    }
    if (PortInterpHideTrueFrame())
        return;   // the game's own frame of an interpolated race frame: not presented, its draws dropped (interp.cpp)
    uint32_t f = 0;
    if (flags & 0xF0) f |= gfx::CLEAR_COLOR;     // D3DCLEAR_TARGET_R/G/B/A
    if (flags & 0x01) f |= gfx::CLEAR_DEPTH;     // D3DCLEAR_ZBUFFER
    if (flags & 0x02) f |= gfx::CLEAR_STENCIL;   // D3DCLEAR_STENCIL
    const D3DVIEWPORT8 &vp = g_xd3d.viewport;
    if (!count || !rects) {
        gfx::Rect r = {(int32_t)vp.X, (int32_t)vp.Y, (int32_t)vp.Width, (int32_t)vp.Height};
        gfx::Clear(f, r, color, z, (uint8_t)stencil);
        return;
    }
    for (DWORD i = 0; i < count; i++) {
        gfx::Rect r = {rects[i].x1, rects[i].y1, rects[i].x2 - rects[i].x1, rects[i].y2 - rects[i].y1};
        gfx::Clear(f, r, color, z, (uint8_t)stencil);
    }
}

static void Screenshot(DWORD frame, int sub = -1)
{
    // at the internal resolution (gfx.h RenderScale): the back buffer and render targets are that big
    UINT w = gfx::ScaledW(XWidthOf(&g_xd3d.backBuffer)), h = gfx::ScaledH(XHeightOf(&g_xd3d.backBuffer));
    std::vector<uint8_t> px((size_t)w * h * 4);
    char name[64];
    if (sub >= 0)   // an extra (interpolated) present after simulation frame `frame` ($B3_SHOTEXTRA)
        snprintf(name, sizeof name, "shot_%lu_%d.png", (unsigned long)frame, sub);
    else
        snprintf(name, sizeof name, "shot_%lu.png", (unsigned long)frame);
    if (gfx::ReadBackBuffer(px.data(), w, h) && gfx::WritePng(name, px.data(), w, h))
        fprintf(stderr, "deburn3: wrote %s\n", name);
    else
        fprintf(stderr, "deburn3: no screenshot of frame %lu (backend %s)\n", (unsigned long)frame,
                gfx::BackendName());
    // $B3_SHOTOUTPUT=1: also write the window's picture as the player sees it (the fitted image with its black bars,
    // at the output size: pc-port.md "PC settings") as out_<n>.png
    if (getenv("B3_SHOTOUTPUT") && sub < 0) {
        uint32_t ow, oh;
        if (gfx::OutputSize(&ow, &oh)) {
            std::vector<uint8_t> op((size_t)ow * oh * 4);
            snprintf(name, sizeof name, "out_%lu.png", (unsigned long)frame);
            if (gfx::ReadOutput(op.data(), ow, oh) && gfx::WritePng(name, op.data(), ow, oh))
                fprintf(stderr, "deburn3: wrote %s (%ux%u)\n", name, ow, oh);
        }
    }
    // $B3_SHOTRT=<data>[,<data>..]: also write those render targets (by their Xbox Data address), as rt_<data>_<n>.png;
    // $B3_SHOTRT=all: every colour render target
    const char *rtEnv = sub < 0 ? getenv("B3_SHOTRT") : NULL;
    DWORD all[64];
    size_t numAll = rtEnv && !strcmp(rtEnv, "all") ? XTargetList(all, 64) : 0;
    if (numAll)
        rtEnv = NULL;
    for (size_t i = 0; i < numAll; i++) {
        DWORD tw, th;
        gfx::Texture t = XTargetTexture(all[i], &tw, &th);
        if (!t)
            continue;
        tw = gfx::ScaledW(tw);
        th = gfx::ScaledH(th);
        std::vector<uint8_t> rp((size_t)tw * th * 4);
        snprintf(name, sizeof name, "rt_%08lX_%lu.png", (unsigned long)all[i], (unsigned long)frame);
        if (gfx::ReadTexture(t, rp.data(), tw, th) && gfx::WritePng(name, rp.data(), tw, th))
            fprintf(stderr, "deburn3: wrote %s\n", name);
    }
    for (const char *p = rtEnv; p && *p;) {
        DWORD data = strtoul(p, (char **)&p, 16), tw, th;
        while (*p == ',')
            p++;
        gfx::Texture t = XTargetTexture(data, &tw, &th);
        if (!t)
            continue;
        tw = gfx::ScaledW(tw);
        th = gfx::ScaledH(th);
        std::vector<uint8_t> rp((size_t)tw * th * 4);
        snprintf(name, sizeof name, "rt_%08lX_%lu.png", (unsigned long)data, (unsigned long)frame);
        if (gfx::ReadTexture(t, rp.data(), tw, th) && gfx::WritePng(name, rp.data(), tw, th))
            fprintf(stderr, "deburn3: wrote %s\n", name);
    }
}

// A named shot for $B3_TESTSCRIPT's `shot` (port/platform/testscript.cpp): shot_<name>.png, and out_<name>.png with
// $B3_SHOTOUTPUT
void PortScreenshotNamed(const char *tag)
{
    UINT w = gfx::ScaledW(XWidthOf(&g_xd3d.backBuffer)), h = gfx::ScaledH(XHeightOf(&g_xd3d.backBuffer));
    std::vector<uint8_t> px((size_t)w * h * 4);
    char name[200];
    snprintf(name, sizeof name, "shot_%s.png", tag);
    if (gfx::ReadBackBuffer(px.data(), w, h) && gfx::WritePng(name, px.data(), w, h))
        fprintf(stderr, "deburn3: wrote %s frame %lu\n", name, (unsigned long)g_xd3d.frame);
    else
        fprintf(stderr, "deburn3: no screenshot %s (backend %s)\n", name, gfx::BackendName());
    uint32_t ow, oh;
    if (getenv("B3_SHOTOUTPUT") && gfx::OutputSize(&ow, &oh)) {
        std::vector<uint8_t> op((size_t)ow * oh * 4);
        snprintf(name, sizeof name, "out_%s.png", tag);
        if (gfx::ReadOutput(op.data(), ow, oh) && gfx::WritePng(name, op.data(), ow, oh))
            fprintf(stderr, "deburn3: wrote %s (%ux%u)\n", name, ow, oh);
    }
}

void PortExitRun(int code)
{
    fprintf(stderr, "deburn3: exiting after frame %lu (code %d)\n", (unsigned long)g_xd3d.frame, code);
    fflush(stderr);
    PortFrameTimeFlush();
    gfx::Shutdown();
    _exit(code);
}

// Frame pacing. The game's frame timer (CFrameTimer::Update 0x1B58E0) only catches up when it falls behind: it never
// waits, because on the Xbox the swap waited for the NTSC vertical blank (59.94 Hz). The PC's present waits for the
// monitor's refresh (or nothing with VSync off), so the swap paces itself to the Xbox rate: the frame limiter
// setting (deburn3.ini frame_limit, $B3_FPS=<hz>; default 59.94; 0 = unlimited, for unattended runs; read every frame,
// the PC SETTINGS screen changes it live). A high-resolution waitable timer sleeps most of the gap, a short spin takes
// the rest; a frame that runs late resets the schedule instead of rushing to catch up.
// The game simulates at least one 1/60 s step per Swap (CFrameTimer::Update(1, 4) never waits), so with the limiter
// off and the real clock the game runs as fast as the Swaps: only right with VSync on a 60 Hz display.
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002   // Windows 10 1803+; older systems fall back below
#endif
static void PaceFrame(unsigned blanks)
{
    static double s_period = -1;      // in QPC ticks; 0 = unlimited
    static float s_hz = -1;
    static LARGE_INTEGER s_freq, s_next;
    static HANDLE s_timer;
    if (s_period < 0) {
        QueryPerformanceFrequency(&s_freq);
        s_timer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
        if (!s_timer)
            s_timer = CreateWaitableTimerW(NULL, TRUE, NULL);
        QueryPerformanceCounter(&s_next);
    }
    float hz = PortSettingsGet().fps;
    if (hz != s_hz) {
        s_hz = hz;
        s_period = hz > 0 ? (double)s_freq.QuadPart / hz : 0;
        QueryPerformanceCounter(&s_next);   // a new rate starts its schedule from now
    }
    if (s_period == 0)
        return;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    s_next.QuadPart += (LONGLONG)(s_period * blanks);
    LONGLONG left = s_next.QuadPart - now.QuadPart;
    if (left <= 0) {
        if (-left > (LONGLONG)(s_period * blanks))
            s_next = now;   // more than a frame late: start again from now
        return;
    }
    LONGLONG spin = s_freq.QuadPart / 1000;   // the last millisecond spins
    if (left > spin && s_timer) {
        LARGE_INTEGER due;
        due.QuadPart = -(LONGLONG)((double)(left - spin) * 1e7 / (double)s_freq.QuadPart);   // 100 ns units, relative
        if (SetWaitableTimer(s_timer, &due, 0, NULL, NULL, FALSE))
            WaitForSingleObject(s_timer, 100);
    }
    do {
        YieldProcessor();
        QueryPerformanceCounter(&now);
    } while (now.QuadPart < s_next.QuadPart);
}

// The game's clock. src/ calls QueryPerformanceCounter (CFrameTimer 0x1B58E0, the AI timer) through the
// xkernel.h shim's macro onto this. Normally the real counter. In an unpaced run ($B3_FPS=0) the game's
// clock is virtual unless $B3_VCLOCK=0: vertical blank n is at exactly n / 59.94 s (plus 10 us per read within the
// frame, so a wait loop without a Swap still moves forward). The game then simulates one 60 Hz step per
// Swap as fast as the host allows, and a scripted run ($B3_INPUT, frame-numbered) does the same thing every
// time instead of depending on the host's speed. $B3_VCLOCK=1 forces it on with pacing too.
static int VirtualClock()
{
    static int s_on = -1;
    if (s_on < 0) {
        const char *v = getenv("B3_VCLOCK");
        const char *f = getenv("B3_FPS");
        s_on = v ? atoi(v) != 0 : (f && atof(f) == 0);
        if (s_on)
            fprintf(stderr, "deburn3: virtual game clock (59.94 Hz per Swap)\n");
    }
    return s_on;
}
bool PortVirtualClock() { return VirtualClock() != 0; }

// $B3_FIXEDTIME=1 with the virtual clock (a test aid, pc-port.md "High refresh rate"): 2004-09-07 12:00:00 UTC plus
// the game time, instead of the system's date and time. CAudioEngine's init seeds the sound player's random
// generator g_soundRandom from the time in seconds, so two runs of one script differed from the boot on.
extern "C" void WINAPI PortGetSystemTime(LPSYSTEMTIME out)
{
    static int s_fixed = -1;
    if (s_fixed < 0) {
        const char *e = getenv("B3_FIXEDTIME");
        s_fixed = e && atoi(e) && VirtualClock() ? 1 : 0;
    }
    if (!s_fixed) {
        GetSystemTime(out);
        return;
    }
    SYSTEMTIME base = {2004, 9, 2, 7, 12, 0, 0, 0};
    FILETIME ft;
    SystemTimeToFileTime(&base, &ft);
    ULARGE_INTEGER u;
    u.LowPart = ft.dwLowDateTime;
    u.HighPart = ft.dwHighDateTime;
    u.QuadPart += (ULONGLONG)((double)s_vblanks / 59.94 * 1e7);
    ft.dwLowDateTime = u.LowPart;
    ft.dwHighDateTime = u.HighPart;
    FileTimeToSystemTime(&ft, out);
}

// The interpolation's present clock (port/include/port/interp.h). With the virtual game clock the presents are
// counted at the interpolation rate: present n is at n / rate seconds (the time of the next present), so a
// scripted run draws the same extra frames every time; the game's own clock stays on the vertical blanks.
double PortPresentClock()
{
    if (VirtualClock()) {
        double rate = PortInterpRateHz();
        return rate > 0.0 ? s_presents / rate : s_vblanks / 59.94;
    }
    // Seconds since the first call, from whole seconds and the remainder as 32-bit integers (agent 48): the plain
    // `(double)now / (double)freq` of the raw counter came out in steps of 1/32 s (461968.7 s of uptime: a float's
    // resolution there; the 32-bit build converts and divides 64-bit integers on the x87, whose precision the game
    // side may leave at 24 bits), so every real-clock wait on this clock (FRAME RATE without VSync, CRASH CAMERAS
    // 60 Hz) landed on a 32 ms grid.
    static LARGE_INTEGER s_freq, s_base;
    if (!s_freq.QuadPart) {
        QueryPerformanceFrequency(&s_freq);
        QueryPerformanceCounter(&s_base);
    }
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    LONGLONG t = now.QuadPart - s_base.QuadPart;
    if (s_freq.QuadPart > 0x7FFFFFFF)   // (not on current Windows: 10 MHz)
        return (double)t / (double)s_freq.QuadPart;
    int secs = (int)(t / s_freq.QuadPart), rem = (int)(t % s_freq.QuadPart);
    return (double)secs + (double)rem / (double)(int)s_freq.QuadPart;
}

void PortPresentWaitUntil(double t)
{
    if (VirtualClock())
        return;
    static HANDLE s_timer;
    static bool s_made;
    if (!s_made) {
        s_made = true;
        s_timer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
        if (!s_timer)
            s_timer = CreateWaitableTimerW(NULL, TRUE, NULL);
    }
    double left = t - PortPresentClock();
    if (left <= 0.0)
        return;
    if (left > 0.1)
        left = 0.1;   // a bound: nothing waits longer than a tenth of a second
    double until = PortPresentClock() + left;
    if (left > 0.001 && s_timer) {   // the last millisecond spins
        LARGE_INTEGER due;
        due.QuadPart = -(LONGLONG)((left - 0.001) * 1e7);
        if (SetWaitableTimer(s_timer, &due, 0, NULL, NULL, FALSE))
            WaitForSingleObject(s_timer, 100);
    }
    while (PortPresentClock() < until)
        YieldProcessor();
}

extern "C" BOOL WINAPI PortQueryPerformanceCounter(LARGE_INTEGER *out)
{
    if (!VirtualClock())
        return QueryPerformanceCounter(out);
    static LARGE_INTEGER s_freq, s_base;
    static LONGLONG s_last;
    if (!s_freq.QuadPart) {
        QueryPerformanceFrequency(&s_freq);
        QueryPerformanceCounter(&s_base);
        // $B3_FIXEDTIME (agent 50): the counter starts at 1000 s instead of the host's uptime. The game reads the
        // counter's absolute value as a seed: BeginRollingStart 0x169390 (src/race/rollingstartcamerastate.cpp) picks the flow cameras'
        // variant (CB3PlayerCameraManager +0x408 / +0x448 / +0x488, 0..11) from its low dword at every race start, which made the
        // race intro's fly-by and the intro cards differ run to run (port-testing.md "Synchronised intros").
        const char *e = getenv("B3_FIXEDTIME");
        if (e && atoi(e))
            s_base.QuadPart = s_freq.QuadPart * 1000;
    }
    LONGLONG t = s_base.QuadPart + (LONGLONG)((double)s_vblanks * (double)s_freq.QuadPart / 59.94);
    if (t <= s_last)
        t = s_last + s_freq.QuadPart / 100000;
    s_last = t;
    out->QuadPart = t;
    return TRUE;
}

void PortHudLayoutFrame();   // port/hud/hudlayout.cpp: the race HUD's view rectangles for the Edges layout
void PortAudioSyncFrame();   // port/audio/mixer.cpp: $B3_AUDIO_NULLSYNC's mix (deterministic scripted runs)
void PortDvdPump();          // port/src/cg1/fs/dvddevice.cpp: $B3_DVDSYNC's disc reads

// The performance overlay (PortSettings::perfOverlay; pc-port.md "Graphics settings"): frames per second and the mean
// frame time over the last half second, and WORK = the part of each frame not spent waiting in the frame limiter
// (the game's frame, its draws and Present), which shows the headroom while the limiter holds 59.94 Hz.
static std::chrono::steady_clock::time_point s_paceEnd;   // when the last PaceFrame returned
static void PerfOverlayBeforePace()
{
    static bool s_was;
    if (!PortSettingsGet().perfOverlay) {
        if (s_was)
            gfx::SetOverlayText(NULL);
        s_was = false;
        return;
    }
    static std::chrono::steady_clock::time_point s_prev, s_window;
    static int s_frames;
    static double s_frameSum, s_workSum;
    std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
    if (!s_was) {
        s_prev = s_window = s_paceEnd = now;
        s_frames = 0;
        s_frameSum = s_workSum = 0.0;
        gfx::SetOverlayText("-- FPS");
        s_was = true;
        return;
    }
    s_frameSum += std::chrono::duration<double, std::milli>(now - s_prev).count();
    s_workSum += std::chrono::duration<double, std::milli>(now - s_paceEnd).count();
    s_prev = now;
    s_frames++;
    double secs = std::chrono::duration<double>(now - s_window).count();
    if (secs >= 0.5 && s_frames) {
        char text[64];
        snprintf(text, sizeof text, "%.0f FPS  %.1f MS  WORK %.1f MS", s_frames / secs, s_frameSum / s_frames,
                 s_workSum / s_frames);
        gfx::SetOverlayText(text);
        s_window = now;
        s_frames = 0;
        s_frameSum = s_workSum = 0.0;
    }
}

// (wb8, browser build) The WebGPU backend paces the game instead of PaceFrame: its render thread presents one frame per
// limiter period (times the frame's blanks) on the page's animation frames and the game thread waits for those
// presents (port/gfx/webgpu, docs/research/pc-port-web.md "Performance (wb8)"). A waitable timer in a browser worker
// wakes up to a Windows timer tick (15.6 ms) late, which made frames miss their animation frame. Always false in the
// Windows build and under Node.js (no WebGPU backend there).
#if defined(__EMSCRIPTEN__)
extern "C" __attribute__((weak)) int b3_wgpu_paces(void);
static bool WebPresentPaces() { return b3_wgpu_paces && b3_wgpu_paces(); }
#else
static bool WebPresentPaces() { return false; }
#endif

// $B3_PRESENTLOG=<a>-<b>: every presented picture of the simulation frames a..b, the extra (interpolated) ones too, as
// 160x90 BGRA images one after the other in presents.raw, and a line for each in presents.csv: single-frame flashes
// that the screenshots of chosen frames miss
static void PresentLog(bool extra)
{
    static int s_on = -1;
    static unsigned long s_a, s_b;
    if (s_on < 0) {
        const char *e = getenv("B3_PRESENTLOG");
        s_on = e && sscanf(e, "%lu-%lu", &s_a, &s_b) == 2;
    }
    if (!s_on || g_xd3d.frame < s_a || g_xd3d.frame > s_b)
        return;
    static uint8_t s_px[160 * 90 * 4];
    static FILE *s_raw = fopen("presents.raw", "wb"), *s_csv = fopen("presents.csv", "w");
    if (!s_raw || !s_csv || !gfx::ReadOutput(s_px, 160, 90))
        return;
    unsigned long sum = 0;
    for (size_t i = 0; i < sizeof s_px; i += 4)
        sum += s_px[i] + s_px[i + 1] + s_px[i + 2];
    fwrite(s_px, 1, sizeof s_px, s_raw);
    fprintf(s_csv, "%u,%lu,%d,%.3f\n", s_presents, (unsigned long)g_xd3d.frame, extra, sum / (160.0 * 90.0 * 3.0));
    fflush(s_raw);
    fflush(s_csv);
}

extern "C" DWORD WINAPI D3DDevice_Swap(DWORD)
{
    if (PortInterpExtraFrame()) {
        // an extra, interpolated frame (port/render/interp.cpp): present only. No frame or vertical-blank count, so
        // the game's clock, the scripted input, the null audio output, screenshots and exits stay on the simulation
        // frames. $B3_SHOTEXTRA=<frame>[,..]: the extra presents after those simulation frames as shot_<frame>_<k>.png
        if (double at = PortInterpExtraAt())
            PortPresentWaitUntil(at);
        PerfOverlayBeforePace();
        s_paceEnd = std::chrono::steady_clock::now();
        PresentLog(true);
        gfx::Present();
        s_presents++;
        PortFrameTimePresent(true);   // $B3_FRAMETIME (port/platform/testscript.cpp)
        static DWORD s_extraOf, s_extraK;
        if (s_extraOf != g_xd3d.frame) {
            s_extraOf = g_xd3d.frame;
            s_extraK = 0;
        }
        s_extraK++;
        if (const char *e = getenv("B3_SHOTEXTRA")) {
            for (const char *p = e; *p;) {
                if (strtoul(p, (char **)&p, 10) == g_xd3d.frame) {
                    Screenshot(g_xd3d.frame, (int)s_extraK);
                    break;
                }
                while (*p == ',' || *p == ' ')
                    p++;
            }
        }
        return g_xd3d.frame;
    }
    XSpriteSelfTest();
    PortHudLayoutFrame();
    unsigned blanks = BlanksPerSwap();
    // an interpolated race frame (interp.cpp) is paced by its extra frames, which were presented in its place: its
    // own picture (the state the option-off game shows) stays in the back buffer, for screenshots
    bool hidden = PortInterpHideTrueFrame();
    if (!hidden)
        PerfOverlayBeforePace();
    if (WebPresentPaces()) {
        // (browser) the WebGPU render thread presents on the animation frames at the limiter's rate
    } else if (!PortInterpPacing())
        PaceFrame(blanks);
    else if (double at = PortInterpTrueFrameAt())
        PortPresentWaitUntil(at);   // without VSync: the next steps at the end of the period
    s_paceEnd = std::chrono::steady_clock::now();
    if (!hidden) {
        PresentLog(false);
        gfx::Present();
        s_presents++;
        PortFrameTimePresent(false);   // $B3_FRAMETIME (port/platform/testscript.cpp)
    }
    g_xd3d.frame++;
    s_vblanks += blanks;
    PortDvdPump();          // $B3_DVDSYNC: the disc reads of this frame (port/src/cg1/fs/dvddevice.cpp)
    PortAudioSyncFrame();
    XTextureCacheFrame();
    DWORD draws;
    unsigned long long verts;
    XDrawStats(&draws, &verts);
    // progress for unattended runs: the first frames, then every 300th, with what was drawn since the last report
    // $B3_WATCHFRAMES=<first>-<last>: report (and print the watches) every frame in that range
    static unsigned long s_wf0 = 1, s_wf1 = 0;
    static int s_wfParsed;
    if (!s_wfParsed) {
        s_wfParsed = 1;
        if (const char *e = getenv("B3_WATCHFRAMES"))
            sscanf(e, "%lu-%lu", &s_wf0, &s_wf1);
    }
    if (g_xd3d.frame <= 3 || g_xd3d.frame % 300 == 0 || (g_xd3d.frame >= s_wf0 && g_xd3d.frame <= s_wf1)) {
        // host frame rate since the last report (wall clock; meaningful in unpaced runs)
        static std::chrono::steady_clock::time_point s_lastT;
        static unsigned long s_lastF;
        std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
        double secs = std::chrono::duration<double>(now - s_lastT).count();
        double fps = s_lastF && secs > 0.0 ? (g_xd3d.frame - s_lastF) / secs : 0.0;
        s_lastT = now;
        s_lastF = g_xd3d.frame;
        // with FRAME RATE above the original, also the presents (simulation + extra frames) per second
        static uint32_t s_lastP;
        double pps = s_lastF && secs > 0.0 ? (s_presents - s_lastP) / secs : 0.0;
        s_lastP = s_presents;
        if (s_presents != g_xd3d.frame)
            fprintf(stderr, "deburn3: frame %lu (%lu draws, %llu vertices so far; %.0f fps, %.0f presents/s)\n",
                    (unsigned long)g_xd3d.frame, (unsigned long)draws, verts, fps, pps);
        else
            fprintf(stderr, "deburn3: frame %lu (%lu draws, %llu vertices so far; %.0f fps)\n",
                    (unsigned long)g_xd3d.frame, (unsigned long)draws, verts, fps);
        // $B3_WATCH=<va>[,<va>..]: dwords of game memory to follow (e.g. a task's state)
        const char *w = getenv("B3_WATCH");
        for (const char *p = w; p && *p;) {
            unsigned long va = strtoul(p, (char **)&p, 16);
            if (va >= 0x10000)
                fprintf(stderr, "deburn3:   [0x%08lX] = 0x%08lX\n", va, *(unsigned long *)(size_t)va);
            while (*p == ',' || *p == ' ')
                p++;
        }
        fflush(stderr);
    }
    // $B3_POKE=<frame>:<va>:<byte>:<count>[,..] (va, byte and count in hex): writes count copies of the byte at va after that
    // Swap. A test aid for scripted survey runs, e.g. 8300:44D0CC:1:24 opens every track variant (g_trackOpen) so
    // a fresh profile's Single Event set-up offers Europe and Far East.
    // <frame>-<last>:.. writes it after every Swap of that range (holds a value; logged at the first frame only).
    // $B3_POKE32 takes the same entries with a dword value instead of byte:count (<frame>[-<last>]:<va>:<dword>).
    for (int wide = 0; wide < 2; wide++) {
        const char *pk = getenv(wide ? "B3_POKE32" : "B3_POKE");
        for (const char *p = pk; p && *p;) {
            unsigned long f = strtoul(p, (char **)&p, 10), last, va = 0, val = 0, n = 1;
            last = f;
            if (*p == '-')
                last = strtoul(p + 1, (char **)&p, 10);
            if (*p == ':')
                va = strtoul(p + 1, (char **)&p, 16);
            if (*p == ':')
                val = strtoul(p + 1, (char **)&p, 16);
            if (!wide && *p == ':')
                n = strtoul(p + 1, (char **)&p, 16);
            if (g_xd3d.frame >= f && g_xd3d.frame <= last && va >= 0x10000 && n <= 0x1000) {
                if (wide)
                    *(unsigned long *)(size_t)va = val;
                else
                    memset((void *)(size_t)va, (int)val, n);
                if (g_xd3d.frame == f)
                    fprintf(stderr, "deburn3: poke%s %lu x %02lX at 0x%08lX (frames %lu-%lu)\n", wide ? "32" : "", n, val,
                            va, f, last);
            }
            while (*p && *p != ',')
                p++;
            while (*p == ',')
                p++;
        }
    }
    static int s_parsed;
    static DWORD s_shots[32], s_numShots, s_lastShot, s_exitAt;
    if (!s_parsed) {
        s_parsed = 1;
        const char *e = getenv("B3_SCREENSHOT");
        for (const char *p = e; p && *p && s_numShots < 32;) {
            s_shots[s_numShots] = strtoul(p, (char **)&p, 10);
            if (s_shots[s_numShots] > s_lastShot)
                s_lastShot = s_shots[s_numShots];
            s_numShots++;
            while (*p == ',' || *p == ' ')
                p++;
        }
        const char *f = getenv("B3_FRAMES");
        s_exitAt = f ? strtoul(f, NULL, 10) : 0;
    }
    for (DWORD i = 0; i < s_numShots; i++)
        if (s_shots[i] == g_xd3d.frame)
            Screenshot(g_xd3d.frame);
    // $B3_SHOTEVERY=<n>[:<from>] (agent 31): also a shot every n frames from frame <from> (default n), for long
    // unattended runs past $B3_SCREENSHOT's 32 frames; it does not end the run (use $B3_FRAMES)
    static DWORD s_every = (DWORD)-1, s_everyFrom;
    if (s_every == (DWORD)-1) {
        s_every = 0;
        if (const char *ev = getenv("B3_SHOTEVERY")) {
            char *q;
            s_every = strtoul(ev, &q, 10);
            s_everyFrom = *q == ':' ? strtoul(q + 1, NULL, 10) : s_every;
        }
    }
    if (s_every && g_xd3d.frame >= s_everyFrom && (g_xd3d.frame - s_everyFrom) % s_every == 0)
        Screenshot(g_xd3d.frame);
    if (g_xd3d.shotRequest) {
        g_xd3d.shotRequest = false;
        Screenshot(g_xd3d.frame);
    }
    PortTestScriptFrame();   // $B3_TESTSCRIPT / $B3_EVENTS (port/platform/testscript.cpp)
    if ((s_numShots && g_xd3d.frame >= s_lastShot) || (s_exitAt && g_xd3d.frame >= s_exitAt)) {
        fprintf(stderr, "deburn3: exiting after frame %lu\n", (unsigned long)g_xd3d.frame);
        fflush(stderr);
        gfx::Shutdown();
        _exit(0);
    }
    return g_xd3d.frame;
}
extern "C" void WINAPI D3DDevice_SetGammaRamp(DWORD, CONST D3DGAMMARAMP *ramp) { g_xd3d.gamma = *ramp; }
