// PC port: Xbox DirectSound streams (the music / speech / movie streams the game feeds with packets), headless: no
// output; each submitted packet completes when its play time has passed (the format's bytes per second, wall
// clock), checked on every call into the stream API, so the game's decode loop runs at the real rate. Completion
// = *pdwCompletedSize = size, *pdwStatus = 0 (XMEDIAPACKET_STATUS_SUCCESS), the completion event set and the
// stream callback called (on the Xbox from a DPC; here on the thread that calls the API).
#include <xtl.h>

#include <deque>

namespace {
struct Packet {
    XMEDIAPACKET p;
    double due;          // seconds
};

double Now()
{
    static LARGE_INTEGER f = {};
    if (!f.QuadPart)
        QueryPerformanceFrequency(&f);
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart / (double)f.QuadPart;
}
}

namespace {
struct Stream : IDirectSoundStream {
    DSSTREAMDESC desc;
    WAVEFORMATEX fmt;
    std::deque<Packet> queue;
    bool paused;
    double tail;         // when the last queued packet finishes
};

void Complete(Stream *s, const XMEDIAPACKET &p, DWORD status)
{
    if (p.pdwCompletedSize)
        *p.pdwCompletedSize = status == 0 ? p.dwMaxSize : 0;
    if (p.pdwStatus)
        *p.pdwStatus = status;
    if (s->desc.lpfnCallback)
        s->desc.lpfnCallback(s->desc.lpvContext, p.pContext, status);
    else if (p.hCompletionEvent)
        SetEvent(p.hCompletionEvent);
}

void Service(Stream *s)
{
    double now = Now();
    while (!s->paused && !s->queue.empty() && s->queue.front().due <= now) {
        Packet k = s->queue.front();
        s->queue.pop_front();
        Complete(s, k.p, 0);
    }
}

double Seconds(const Stream *s, DWORD bytes)
{
    DWORD rate = s->fmt.nAvgBytesPerSec ? s->fmt.nAvgBytesPerSec : 44100 * 4;
    return (double)bytes / rate;
}
}

extern "C" {
HRESULT WINAPI DirectSoundCreateStream(LPCDSSTREAMDESC d, LPDIRECTSOUNDSTREAM *out)
{
    Stream *s = new Stream();
    s->desc = *d;
    if (d->lpwfxFormat)
        s->fmt = *d->lpwfxFormat;
    s->paused = false;
    s->tail = 0;
    *out = s;
    return S_OK;
}

ULONG WINAPI IDirectSoundStream_Release(LPDIRECTSOUNDSTREAM ps)
{
    Stream *s = (Stream *)ps;
    while (!s->queue.empty()) {
        Packet k = s->queue.front();
        s->queue.pop_front();
        Complete(s, k.p, (DWORD)E_ABORT);   // XMEDIAPACKET_STATUS_FLUSHED
    }
    delete s;
    return 0;
}

HRESULT WINAPI IDirectSoundStream_GetStatus(LPDIRECTSOUNDSTREAM ps, LPDWORD status)
{
    Stream *s = (Stream *)ps;
    Service(s);
    DWORD max = s->desc.dwMaxAttachedPackets ? s->desc.dwMaxAttachedPackets : 1;
    *status = s->queue.size() < max ? XMO_STATUSF_ACCEPT_INPUT_DATA : 0;
    return S_OK;
}

HRESULT WINAPI IDirectSoundStream_Process(LPDIRECTSOUNDSTREAM ps, LPCXMEDIAPACKET in, LPCXMEDIAPACKET)
{
    Stream *s = (Stream *)ps;
    Service(s);
    if (in->pdwStatus)
        *in->pdwStatus = XMEDIAPACKET_STATUS_PENDING;
    double start = s->tail > Now() ? s->tail : Now();
    Packet k = {*in, start + Seconds(s, in->dwMaxSize)};
    s->tail = k.due;
    s->queue.push_back(k);
    return S_OK;
}

HRESULT WINAPI IDirectSoundStream_Discontinuity(LPDIRECTSOUNDSTREAM ps) { Service((Stream *)ps); return S_OK; }

HRESULT WINAPI IDirectSoundStream_SetFormat(LPDIRECTSOUNDSTREAM ps, LPCWAVEFORMATEX f)
{
    if (f)
        ((Stream *)ps)->fmt = *f;
    return S_OK;
}

HRESULT WINAPI IDirectSoundStream_SetVolume(LPDIRECTSOUNDSTREAM ps, LONG) { Service((Stream *)ps); return S_OK; }
HRESULT WINAPI IDirectSoundStream_SetHeadroom(LPDIRECTSOUNDSTREAM, DWORD) { return S_OK; }
HRESULT WINAPI IDirectSoundStream_SetMixBins(LPDIRECTSOUNDSTREAM, LPCDSMIXBINS) { return S_OK; }
HRESULT WINAPI IDirectSoundStream_SetMixBinVolumes(LPDIRECTSOUNDSTREAM ps, LPCDSMIXBINS)
{
    Service((Stream *)ps);
    return S_OK;
}

HRESULT WINAPI IDirectSoundStream_Pause(LPDIRECTSOUNDSTREAM ps, DWORD pause)
{
    Stream *s = (Stream *)ps;
    Service(s);
    bool p = pause == DSSTREAMPAUSE_PAUSE;
    if (s->paused && !p) {   // resume: shift the queue by the paused time (approximately: restart from now)
        double t = Now();
        for (Packet &k : s->queue) {
            k.due = t + Seconds(s, k.p.dwMaxSize);
            t = k.due;
        }
        s->tail = t;
    }
    s->paused = p;
    return S_OK;
}

HRESULT WINAPI IDirectSoundStream_PauseEx(LPDIRECTSOUNDSTREAM ps, REFERENCE_TIME, DWORD pause)
{
    return IDirectSoundStream_Pause(ps, pause);
}

HRESULT WINAPI IDirectSoundStream_FlushEx(LPDIRECTSOUNDSTREAM ps, REFERENCE_TIME, DWORD)
{
    Stream *s = (Stream *)ps;
    while (!s->queue.empty()) {
        Packet k = s->queue.front();
        s->queue.pop_front();
        Complete(s, k.p, (DWORD)E_ABORT);
    }
    s->tail = 0;
    return S_OK;
}

HRESULT WINAPI IDirectSoundStream_Flush(LPDIRECTSOUNDSTREAM ps) { return IDirectSoundStream_FlushEx(ps, 0, 0); }
}
