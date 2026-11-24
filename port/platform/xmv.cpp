// PC port: the XDK's XMV video decoder (port/include/xmv.h) as a placeholder: every movie is a black 640x480
// stream at 30 frames a second that ends after $B3_XMV_FRAMES frames (default 90) unless it loops. CXmvMovie (src/cg1/movie/moviectl.cpp) never checks the creation result,
// so a decoder object always exists. A movie must not end at once: the front end's background movie object
// (g_frontEndMovie 0x4D41D8, which include/frontend/fecommon.h also names g_feCamera) reports m_finished (+0x61,
// fecommon.h's "m_fixed") and FeCameraSetup then reads a null viewport. Intros are skipped with a button, as on the
// Xbox. A real decoder (the WMV-family XMV streams, or pre-converted video) replaces this file.
#include <xmv.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct XMVDecoder {
    unsigned frames;
    bool loop;         // creation flag 2 (CXmvMovie::Open passes it for movie flag 1: the front end's _FEMain background)
    bool terminated;   // TerminateImmediately: the next GetNextFrame reports the end (CB3FrontEnd::Func_154A0
                       // 0x154A0 loops on the movie until it does: leaving the front end hung without it)
};

extern "C" HRESULT __stdcall XMVDecoder_CreateDecoderForFile(DWORD flags, LPCSTR file, XMVDecoder **out)
{
    fprintf(stderr, "b3port: XMV movie %s (flags 0x%lX): not decoded yet (black)\n", file ? file : "?",
            (unsigned long)flags);
    *out = new XMVDecoder();
    (*out)->loop = (flags & 2) != 0;
    return S_OK;
}

extern "C" void __stdcall XMVDecoder_CloseDecoder(XMVDecoder *d) { delete d; }
extern "C" void __stdcall XMVDecoder_TerminateImmediately(XMVDecoder *d)
{
    if (d)
        d->terminated = true;
}

extern "C" void __stdcall XMVDecoder_GetVideoDescriptor(XMVDecoder *, XMVVIDEO_DESC *desc)
{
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
    if (d->terminated || (d->frames > s_length && !d->loop)) {
        *result = XMV_ENDOFFILE;
        return S_OK;
    }
    *result = XMV_NEWFRAME;
    if (time)
        *time = d->frames * 1000 / 30;
    return S_OK;
}
