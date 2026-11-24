// PC port: the Xbox Direct3D object and device: creation, render targets, Clear, Swap (port/xd3d/xd3d.h).
//
// The device starts the graphics backend (port/gfx: Vulkan, or headless with $B3_GFX=headless). Swap presents
// the frame; $B3_SCREENSHOT=<n>[,<m>..] writes the back buffer of those frames to shot_<n>.png in the working
// directory and exits after the last one ($B3_FRAMES=<n> exits after n frames without a picture).
#include "xd3d.h"

#include <port/window.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

XD3DState g_xd3d;

// D3D's globals live at their Xbox addresses (absolute symbols, tools/portdata.py; addresses of D3D__RenderState,
// D3D__TextureState and D3D__DirtyFlags from config/symbols.csv), shared with the game's names for them.
extern "C" D3DDevice *D3D__pDevice;   // 0x0035FB48 (the game reads it as g_pD3DDevice: src/render/render_006.cpp)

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
void XUpdateViewportConstants()
{
    const D3DVIEWPORT8 &vp = g_xd3d.viewport;
    float z = XDepthScale();
    float *scale = g_xd3d.vsConstants[58], *offset = g_xd3d.vsConstants[59];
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
    fprintf(stderr, "b3port: D3D device %ux%u format 0x%X depth 0x%X multisample 0x%X flags 0x%X interval 0x%X\n", w, h,
            (unsigned)pp->BackBufferFormat, (unsigned)zf, (unsigned)pp->MultiSampleType, (unsigned)pp->Flags,
            (unsigned)pp->FullScreen_PresentationInterval);
    gfx::InitDesc d = {"Burnout 3 (PC port)", w, h};
    if (!gfx::Init(d)) {
        fprintf(stderr, "b3port: no graphics backend\n");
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
    // the Xbox resets the viewport to the whole new target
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

static void Screenshot(DWORD frame)
{
    UINT w = XWidthOf(&g_xd3d.backBuffer), h = XHeightOf(&g_xd3d.backBuffer);
    std::vector<uint8_t> px((size_t)w * h * 4);
    char name[64];
    snprintf(name, sizeof name, "shot_%lu.png", (unsigned long)frame);
    if (gfx::ReadBackBuffer(px.data(), w, h) && gfx::WritePng(name, px.data(), w, h))
        fprintf(stderr, "b3port: wrote %s\n", name);
    else
        fprintf(stderr, "b3port: no screenshot of frame %lu (backend %s)\n", (unsigned long)frame,
                gfx::BackendName());
}

// Frame pacing. The game's frame timer (CFrameTimer::Update 0x1B58E0) only catches up when it falls behind: it never
// waits, because on the Xbox the swap waited for the NTSC vertical blank (59.94 Hz). The PC's present waits for the
// monitor's refresh (or nothing with $B3_VSYNC=0), so the swap paces itself to the Xbox rate: $B3_FPS=<hz>
// (default 59.94; 0 = unlimited, for unattended runs). A high-resolution waitable timer sleeps most of the gap, a
// short spin takes the rest; a frame that runs late resets the schedule instead of rushing to catch up.
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002   // Windows 10 1803+; older systems fall back below
#endif
static void PaceFrame()
{
    static double s_period = -1;      // in QPC ticks; 0 = unlimited
    static LARGE_INTEGER s_freq, s_next;
    static HANDLE s_timer;
    if (s_period < 0) {
        const char *e = getenv("B3_FPS");
        double hz = e ? atof(e) : 59.94;
        QueryPerformanceFrequency(&s_freq);
        s_period = hz > 0 ? (double)s_freq.QuadPart / hz : 0;
        s_timer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
        if (!s_timer)
            s_timer = CreateWaitableTimerW(NULL, TRUE, NULL);
        QueryPerformanceCounter(&s_next);
    }
    if (s_period == 0)
        return;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    s_next.QuadPart += (LONGLONG)s_period;
    LONGLONG left = s_next.QuadPart - now.QuadPart;
    if (left <= 0) {
        if (-left > (LONGLONG)s_period)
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

extern "C" DWORD WINAPI D3DDevice_Swap(DWORD)
{
    PaceFrame();
    gfx::Present();
    g_xd3d.frame++;
    XTextureCacheFrame();
    DWORD draws, verts;
    XDrawStats(&draws, &verts);
    // progress for unattended runs: the first frames, then every 300th, with what was drawn since the last report
    if (g_xd3d.frame <= 3 || g_xd3d.frame % 300 == 0) {
        fprintf(stderr, "b3port: frame %lu (%lu draws, %lu vertices so far)\n", (unsigned long)g_xd3d.frame,
                (unsigned long)draws, (unsigned long)verts);
        // $B3_WATCH=<va>[,<va>..]: dwords of game memory to follow (e.g. a task's state)
        const char *w = getenv("B3_WATCH");
        for (const char *p = w; p && *p;) {
            unsigned long va = strtoul(p, (char **)&p, 16);
            if (va >= 0x10000)
                fprintf(stderr, "b3port:   [0x%08lX] = 0x%08lX\n", va, *(unsigned long *)(size_t)va);
            while (*p == ',' || *p == ' ')
                p++;
        }
        fflush(stderr);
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
    if ((s_numShots && g_xd3d.frame >= s_lastShot) || (s_exitAt && g_xd3d.frame >= s_exitAt)) {
        fprintf(stderr, "b3port: exiting after frame %lu\n", (unsigned long)g_xd3d.frame);
        fflush(stderr);
        gfx::Shutdown();
        _exit(0);
    }
    return g_xd3d.frame;
}
extern "C" void WINAPI D3DDevice_SetGammaRamp(DWORD, CONST D3DGAMMARAMP *ramp) { g_xd3d.gamma = *ramp; }
