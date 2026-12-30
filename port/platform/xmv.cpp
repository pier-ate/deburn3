// PC port: the XDK's XMV video decoder (port/include/xmv.h) on b3xmv.dll (FFmpeg's WMV2 decoder and the port's
// reader of the XMV container: port/audio/ffmpeg/b3xmv.h, built from the pinned FFmpeg release by
// tools/portdeps.py build_xmv, LGPL 2.1+ in its own DLL, delay-loaded).
//
// The game (CXmvMovie, src/cg1/movie/moviectl.cpp) opens a movie with XMVDecoder_CreateDecoderForFile, sets up two
// 32-bit linear texture surfaces (D3DFMT_LIN_A8R8G8B8, width x height of the descriptor) and calls GetNextFrame
// with one of them each frame (CXmvMovie::Update: as many calls as its own clock is ahead, at most five); a new
// frame is written into the surface (B G R A in memory) and the renderer's texture cache sees the changed memory.
// Decoder flags (xmv.h): 1 XMVFLAG_UNSYNCHRONIZED_PLAYBACK (every call returns the next frame; CXmvMovie movie flag
// 2), 2 XMVFLAG_FULL_LOOP (movie flag 1: the front end's _FEMain background). Without flag 1 the decoder keeps the
// movie on its own clock from the first call: a frame is returned once its time has come (late frames are
// decoded and dropped), else XMV_NOFRAME. The clock is the game's (PortQueryPerformanceCounter: the real counter,
// or the virtual 59.94 Hz one of unpaced runs), so scripted runs see the same frames. The XMV files' audio tracks
// (none in Burnout 3's movies) are not decoded: the game never enables them (the boot movies' soundtracks are
// movie.xwb entries).
//
// Without b3xmv.dll, for a file it cannot read, or with $B3_XMV=0, a movie is a black stream of $B3_XMV_FRAMES
// frames (default 90) at 30 frames a second, as before. $B3_XMV_FRAMES also cuts real non-looping movies after
// that many GetNextFrame calls; scripted runs ($B3_INPUT set) default to 90, so input scripts written against the
// placeholder keep their timing (set B3_XMV_FRAMES=0 to see whole movies in a scripted run). A movie must not end at once in that case: the front end's background movie
// (g_frontEndMovie 0x4D41D8) reports m_finished (+0x61) and SetupMovieSprite then reads a null viewport.
// XMVDecoder_TerminateImmediately ends a movie at the next call (CB3FrontEnd::CloseMovie 0x154A0 loops on it).
#include <xmv.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../audio/ffmpeg/b3xmv.h"
#include <port/settings.h>
#include <port/testscript.h>
#include <port/window.h>

#ifdef __EMSCRIPTEN__
#include <port/disc.h>   // PortDiscIsImage
#endif
#if defined(_MSC_VER) || defined(__EMSCRIPTEN__)   // (web build: port/web/include/delayimp.h: the decoder is linked in)
#include <delayimp.h>   // __HrLoadAllImportsForDll: a missing b3xmv.dll leaves the movies black instead of faulting
#endif

namespace {

bool Trace()
{
    static int on = -1;
    if (on < 0)
        on = getenv("B3_XMVLOG") != NULL;
    return on != 0;
}

bool LoadDecoder()
{
    static int s_ok = -1;
    if (s_ok < 0) {
#if defined(_MSC_VER) || defined(__EMSCRIPTEN__)
        s_ok = SUCCEEDED(__HrLoadAllImportsForDll("b3xmv.dll"));
#else
        s_ok = 1;
#endif
        if (!s_ok)
            fprintf(stderr, "deburn3: b3xmv.dll did not load: movies stay black\n");
        else if (Trace())
            fprintf(stderr, "xmv: decoder %s\n", b3xmv_version());
    }
    return s_ok == 1;
}

// The game's clock in milliseconds.
double NowMs()
{
    static LARGE_INTEGER s_freq;
    if (!s_freq.QuadPart)
        ::QueryPerformanceFrequency(&s_freq);
    LARGE_INTEGER t;
    PortQueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1000.0 / (double)s_freq.QuadPart;
}

} // namespace

struct XMVDecoder {
    DWORD flags;
    bool terminated;
    char name[MAX_PATH];
    // b3xmv (0 = the black placeholder)
    B3Xmv *dec;
    B3XmvInfo info;
    unsigned char *frame;       // the decoded frame held until its time (B G R A, width x height)
    unsigned char *ahead;       // scratch for the frame after it (synchronised playback drops late frames)
    bool pending;               // `frame` holds a frame not yet handed out
    unsigned pendingTime;       // its time on the movie's continuous clock (ms; loop passes add up)
    unsigned loopBase;          // time of the current pass's start (looping)
    unsigned lastTime;          // the time of the last decoded frame of this pass
    bool eof;
    double start;               // clock origin of synchronised playback (set at the first call), < 0 = unset
    unsigned shown, dropped;    // frames handed out / decoded but late
    // placeholder
    unsigned frames;
    bool skipArmed;             // the skip buttons were seen released since the movie opened
};

namespace {

// Decodes the next frame into `buf` and its continuous time into *at; false at the end of a non-looping movie
// (or on an error). A looping movie's next pass starts one frame after the last frame of this one.
bool DecodeInto(XMVDecoder *d, unsigned char *buf, unsigned *at)
{
    for (int attempt = 0; attempt < 2; attempt++) {
        unsigned t = 0;
        int r = b3xmv_decode(d->dec, buf, d->info.width * 4, &t);
        if (r == 1) {
            d->lastTime = t;
            *at = d->loopBase + t;
            return true;
        }
        if (r < 0 || !(d->flags & 2))
            break;
        d->loopBase += d->lastTime + 1000 / (d->info.fps ? d->info.fps : 30);
        b3xmv_rewind(d->dec);
        if (Trace())
            fprintf(stderr, "xmv: %s loops (pass starts at %u ms)\n", d->name, d->loopBase);
    }
    d->eof = true;
    return false;
}

void CopyToSurface(XMVDecoder *d, D3DSurface *surface)
{
    if (!surface)
        return;
    D3DSURFACE_DESC desc;
    surface->GetDesc(&desc);
    D3DLOCKED_RECT lr;
    D3DSurface_LockRect(surface, &lr, NULL, 0);
    if (!lr.pBits)
        return;
    unsigned w = desc.Width < (UINT)d->info.width ? desc.Width : (UINT)d->info.width;
    unsigned h = desc.Height < (UINT)d->info.height ? desc.Height : (UINT)d->info.height;
    for (unsigned y = 0; y < h; y++)
        memcpy((unsigned char *)lr.pBits + (size_t)y * lr.Pitch, d->frame + (size_t)y * d->info.width * 4, w * 4);
}

HRESULT PlaceholderFrame(XMVDecoder *d, D3DSurface *surface, XMVRESULT *result, DWORD *time)
{
    if (d->frames < 2 && surface) {   // both of the movie's frame surfaces once
        D3DSURFACE_DESC desc;
        surface->GetDesc(&desc);
        D3DLOCKED_RECT lr;
        D3DSurface_LockRect(surface, &lr, NULL, 0);
        if (lr.pBits)
            memset(lr.pBits, 0, (size_t)lr.Pitch * desc.Height);
    }
    d->frames++;
    static unsigned s_length;   // $B3_XMV_FRAMES: frames before a movie ends (default 90 = 3 s)
    if (!s_length) {
        const char *e = getenv("B3_XMV_FRAMES");
        s_length = e && atoi(e) > 2 ? (unsigned)atoi(e) : 90;
    }
    if (d->terminated || (d->frames > s_length && !(d->flags & 2))) {
        *result = XMV_ENDOFFILE;
        return S_OK;
    }
    *result = XMV_NEWFRAME;
    if (time)
        *time = d->frames * 1000 / 30;
    return S_OK;
}

// Movie skipping (PC setting [input] skip_movies, $B3_MOVIESKIP; pc-port.md "Movies"): A, B or Start on any connected
// pad ends a non-looping movie, which the game sees as XMV_ENDOFFILE, as when the movie runs out (the mode intros a
// new save plays once, the boot logos). The looping front-end background is never skipped. The buttons must first be
// seen released after the movie opens, so the press that started it does not end it. Scripted runs keep the old
// behaviour (their input scripts are timed against whole or capped movies) unless $B3_MOVIESKIP is set.
bool SkipPressed(XMVDecoder *d)
{
    if ((d->flags & 2) || !PortSettingsGet().skipMovies)
        return false;
    static int s_off = -1;
    if (s_off < 0)
        s_off = PortRunScripted() && !getenv("B3_MOVIESKIP");
    if (s_off)
        return false;
    bool down = false;
    uint32_t pads = PortPadsConnected();
    for (uint32_t p = 0; p < 4; p++) {
        if (!(pads & (1u << p)))
            continue;
        PortPadState st;
        PortPadRead(p, &st);
        if ((st.buttons & 0x0010) || st.analog[0] > 0x40 || st.analog[1] > 0x40)   // START, analog A, analog B
            down = true;
    }
    if (!down) {
        d->skipArmed = true;
        return false;
    }
    if (d->skipArmed && Trace())
        fprintf(stderr, "xmv: %s skipped\n", d->name);
    return d->skipArmed;
}

} // namespace

extern "C" HRESULT __stdcall XMVDecoder_CreateDecoderForFile(DWORD flags, LPCSTR file, XMVDecoder **out)
{
    XMVDecoder *d = new XMVDecoder();
    d->flags = flags;
    d->start = -1;
    strncpy(d->name, file ? file : "?", sizeof d->name - 1);
    *out = d;
    PortTestScriptFileOpened(file);   // `file:` conditions / B3_EVENTS=2 (port/platform/testscript.cpp; porttest movies)
    char path[MAX_PATH];
    const char *off = getenv("B3_XMV");
    if (file && !(off && *off == '0') && LoadDecoder()) {
        const char *p = PortMapPath(file, path);
#ifdef __EMSCRIPTEN__
        // the web build reads the movie from the disc image through a stream backed by the disc reader
        // (port/web/platform/browserfs.cpp __wrap_fopen), not from a copy of it in the cache folder
        if (PortDiscIsImage()) {
            snprintf(path, MAX_PATH, "\x01" "b3disc:%s", file);
            p = path;
        }
#endif
        d->dec = b3xmv_open(p);
    }
    if (d->dec) {
        b3xmv_info(d->dec, &d->info);
        d->frame = (unsigned char *)calloc((size_t)d->info.width * d->info.height, 4);
        d->ahead = (unsigned char *)calloc((size_t)d->info.width * d->info.height, 4);
        if (Trace())
            fprintf(stderr, "xmv: %s (flags 0x%lX): %dx%d, %d ms, %d fps, %d audio track(s)\n", file,
                    (unsigned long)flags, d->info.width, d->info.height, d->info.duration_ms, d->info.fps,
                    d->info.audio_tracks);
    } else {
        fprintf(stderr, "deburn3: XMV movie %s (flags 0x%lX): not decoded (black)\n", file ? file : "?",
                (unsigned long)flags);
    }
    return S_OK;
}

extern "C" void __stdcall XMVDecoder_CloseDecoder(XMVDecoder *d)
{
    if (!d)
        return;
    if (d->dec) {
        if (Trace())
            fprintf(stderr, "xmv: %s closed after %u frames shown, %u late frames dropped\n", d->name, d->shown,
                    d->dropped);
        b3xmv_close(d->dec);
    }
    free(d->frame);
    free(d->ahead);
    delete d;
}

extern "C" void __stdcall XMVDecoder_TerminateImmediately(XMVDecoder *d)
{
    if (d)
        d->terminated = true;
}

extern "C" void __stdcall XMVDecoder_GetVideoDescriptor(XMVDecoder *d, XMVVIDEO_DESC *desc)
{
    if (d && d->dec) {
        desc->Width = (DWORD)d->info.width;
        desc->Height = (DWORD)d->info.height;
        desc->FramesPerSecond = (DWORD)d->info.fps;
        desc->AudioStreamCount = (DWORD)d->info.audio_tracks;
        return;
    }
    desc->Width = 640;
    desc->Height = 480;
    desc->FramesPerSecond = 30;
    desc->AudioStreamCount = 0;
}

extern "C" HRESULT __stdcall XMVDecoder_GetNextFrame(XMVDecoder *d, D3DSurface *surface, XMVRESULT *result,
                                                     DWORD *time)
{
    if (!d) {
        *result = XMV_FAIL;
        return E_FAIL;
    }
    if (!d->terminated && SkipPressed(d))
        d->terminated = true;
    if (!d->dec)
        return PlaceholderFrame(d, surface, result, time);
    // $B3_XMV_FRAMES caps a non-looping movie at that many calls, as the placeholder decoder did; scripted runs
    // ($B3_INPUT) default to its 90 so the frame numbers of existing input scripts still land on the same screens
    static int s_cap = -1;
    if (s_cap < 0) {
        const char *e = getenv("B3_XMV_FRAMES");
        const char *in = getenv("B3_INPUT");
        s_cap = e && *e ? atoi(e) : in && *in ? 90 : 0;
    }
    if (s_cap > 0 && !(d->flags & 2) && ++d->frames > (unsigned)s_cap)
        d->terminated = true;
    if (d->terminated) {
        *result = XMV_ENDOFFILE;
        return S_OK;
    }
    if (!d->pending && !d->eof)
        d->pending = DecodeInto(d, d->frame, &d->pendingTime);
    if (!d->pending) {
        *result = XMV_ENDOFFILE;
        return S_OK;
    }
    bool aheadHeld = false;
    unsigned aheadTime = 0;
    if (!(d->flags & 1)) {   // synchronised: hand the frame out once its time has come, drop late ones
        double now = NowMs();
        if (d->start < 0)
            d->start = now - d->pendingTime;
        double at = now - d->start;
        if (d->pendingTime > at) {
            *result = XMV_NOFRAME;
            return S_OK;
        }
        // frames after it that are due too replace it (decoded and dropped; at most a second's worth a call); the
        // first one not yet due is kept for the next call
        for (int skip = 0; skip < 60 && !d->eof; skip++) {
            if (!DecodeInto(d, d->ahead, &aheadTime))
                break;
            if (aheadTime > at) {
                aheadHeld = true;
                break;
            }
            unsigned char *t = d->frame;
            d->frame = d->ahead;
            d->ahead = t;
            d->pendingTime = aheadTime;
            d->dropped++;
        }
    }
    CopyToSurface(d, surface);
    if (time)
        *time = d->pendingTime;
    d->shown++;
    if (aheadHeld) {
        unsigned char *t = d->frame;
        d->frame = d->ahead;
        d->ahead = t;
        d->pendingTime = aheadTime;
    } else {
        d->pending = false;
    }
    *result = XMV_NEWFRAME;
    return S_OK;
}
