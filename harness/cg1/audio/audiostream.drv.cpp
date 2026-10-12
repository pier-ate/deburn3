// Harness driver for src/cg1/audio/audiostream.cpp.
#include <math.h>
#include "cg1/audiostream.h"
#include "core/rdataconst.h"
extern const float g_k3A7950 = 20.0f;
extern const float g_k3A2928 = 100.0f;
#include "common/pin.h"

// dsound.lib / xapilib.lib: ordinary machine code (stdcall); escape the pointers they get.
static void (*volatile g_dsHook)();
volatile int g_dsSink;
const void *volatile g_dsEscape;
#define ESC(p) (g_dsEscape = (const void *)(p))

extern "C" {
HRESULT WINAPI DirectSoundCreateStream(LPCDSSTREAMDESC d, LPDIRECTSOUNDSTREAM *s) { ESC(d); ESC(s); g_dsHook(); *s = (LPDIRECTSOUNDSTREAM)g_dsEscape; return 0; }
HRESULT WINAPI IDirectSoundStream_SetFormat(LPDIRECTSOUNDSTREAM s, LPCWAVEFORMATEX f) { ESC(s); ESC(f); g_dsHook(); return 1; }
HRESULT WINAPI IDirectSoundStream_SetVolume(LPDIRECTSOUNDSTREAM s, LONG v) { ESC(s); g_dsHook(); return v; }
HRESULT WINAPI IDirectSoundStream_SetHeadroom(LPDIRECTSOUNDSTREAM s, DWORD h) { ESC(s); g_dsHook(); return h + 1; }
HRESULT WINAPI IDirectSoundStream_SetMixBins(LPDIRECTSOUNDSTREAM s, LPCDSMIXBINS m) { ESC(s); ESC(m); g_dsHook(); return 2; }
HRESULT WINAPI IDirectSoundStream_SetMixBinVolumes(LPDIRECTSOUNDSTREAM s, LPCDSMIXBINS m) { ESC(s); ESC(m); g_dsHook(); return 3; }
HRESULT WINAPI IDirectSoundStream_Pause(LPDIRECTSOUNDSTREAM s, DWORD p) { ESC(s); g_dsHook(); return p + 4; }
HRESULT WINAPI IDirectSoundStream_FlushEx(LPDIRECTSOUNDSTREAM s, REFERENCE_TIME t, DWORD f) { ESC(s); g_dsHook(); return (HRESULT)t + f; }
HRESULT WINAPI WmaCreateInMemoryDecoderEx(LPFNWMAXMODATACALLBACK cb, LPVOID c, DWORD y, LPWAVEFORMATEX f, XWmaFileMediaObject **o)
{ ESC(cb); ESC(c); ESC(f); ESC(o); g_dsHook(); *o = (XWmaFileMediaObject *)g_dsEscape; return y; }
DWORD WINAPI SetFilePointer(HANDLE h, LONG d, PLONG hi, DWORD m) { ESC(hi); g_dsHook(); return (DWORD)h + d + m; }
}
PIN_FUNC(DirectSoundCreateStream); PIN_FUNC(IDirectSoundStream_SetFormat); PIN_FUNC(IDirectSoundStream_SetVolume);
PIN_FUNC(IDirectSoundStream_SetHeadroom); PIN_FUNC(IDirectSoundStream_SetMixBins); PIN_FUNC(IDirectSoundStream_SetMixBinVolumes);
PIN_FUNC(IDirectSoundStream_Pause); PIN_FUNC(IDirectSoundStream_FlushEx); PIN_FUNC(WmaCreateInMemoryDecoderEx);
PIN_FUNC(SetFilePointer);

SStreamGroupVolume g_streamGroupVolumes[4];
CAudioStreamPool g_pool;
CAudioStream *g_stream;
static int (*volatile g_pick)();
BYTE g_buffers[16];
CFileDevice *g_streamDevice;

// 0x1CA411 etc.: the audio engine's pool calls (pool in EBX for the per-frame ones).
extern "C" __declspec(dllexport) int HarnessPool(int which, CAudioStreamPool *pool)
{
    switch (which) {
    case 0: pool->Init(0xC0000, 2, g_streamDevice, g_buffers); break;
    case 1: g_pick(); pool->Update(); g_pick(); pool->SetPaused(which != 1); pool->StopAll(); pool->Shutdown(); break;
    }
    return 0;
}

// Front end / race callers: pool in ESI, stream in EDI or EAX.
extern "C" __declspec(dllexport) int HarnessStream(const char *path, int song, int offset)
{
    CAudioStreamPool *pool = &g_pool;
    CAudioStream *s = pool->Allocate();
    g_pick();
    int r = s->Play(path, song, offset);
    r += s->IsLoading();
    r += s->IsNotPlaying();
    s->SetMixVolumes(1.0f, 0.5f, 0.0f, 0.25f);
    s->Resume();
    s->Stop();
    r += s->LoadBank(path);
    r += s->Close();
    pool->Free(s);
    return r;
}
