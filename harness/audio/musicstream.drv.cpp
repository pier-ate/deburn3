// Harness driver for src/audio/musicstream.cpp.
#include "common/conv.h"
#include "common/pin.h"
#include "audio/musicstream.h"
#include "core/rdataconst.h"
#include "gamemodes/memorymanagerxbox.h"
extern const float g_k3A7950 = 20.0f;
extern const float g_k3A2928 = 100.0f;


static void (*volatile g_fp)();
volatile int g_nextB;
volatile int g_sink;
void *volatile g_escape;

// Globals owned by other TUs; the game writes them elsewhere.
__declspec(align(16)) char g_statusTableStorage[0x9F8];   // 0x003F9CC0 (tools/partmember.py)
#pragma comment(linker, "/alternatename:?g_memoryManager@@3UCB3MemoryManagerXBox@@A=?g_statusTableStorage@@3PADA")
void *volatile harness_escape_g_statusTable[] = { &g_memoryManager };
// g_musicRandom: defined in src/audio/musicstream.cpp (tools/datadefs.py)
struct SStreamGroupLevel { float frequencyScale; float volume; };
SStreamGroupLevel g_streamGroupLevels[16];      // g_musicVolumeScale is its [13].volume
void *volatile harness_escape[] = {&g_memoryManager.m_musicBuffer.busy, 
    &g_memoryManager.mode, &g_musicRandom, &g_musicVolumeScale, &g_fileDevice, &g_musicPlayer};

// XDK (dsound.lib / xapilib.lib): standard conventions, outside LTCG. Pointer arguments escape and
// out-buffers are written.
extern "C" HRESULT WINAPI DirectSoundCreateStream(LPCDSSTREAMDESC d, LPDIRECTSOUNDSTREAM *s)
{ g_escape = (void *)d; g_escape = s; g_fp(); *s = (LPDIRECTSOUNDSTREAM)g_escape; return 0; }
extern "C" HRESULT WINAPI IDirectSoundStream_SetMixBins(LPDIRECTSOUNDSTREAM s, LPCDSMIXBINS m)
{ g_escape = (void *)m; g_fp(); return (HRESULT)s; }
extern "C" HRESULT WINAPI IDirectSoundStream_SetMixBinVolumes(LPDIRECTSOUNDSTREAM s, LPCDSMIXBINS m)
{ g_escape = (void *)m; g_fp(); return (HRESULT)s + 1; }
extern "C" HRESULT WINAPI IDirectSoundStream_SetHeadroom(LPDIRECTSOUNDSTREAM s, DWORD h)
{ g_sink = h; g_fp(); return (HRESULT)s + 2; }
extern "C" HRESULT WINAPI IDirectSoundStream_SetVolume(LPDIRECTSOUNDSTREAM s, LONG v)
{ g_sink = v; g_fp(); return (HRESULT)s + 3; }
extern "C" HRESULT WINAPI IDirectSoundStream_Pause(LPDIRECTSOUNDSTREAM s, DWORD p)
{ g_sink = p + 1; g_fp(); return (HRESULT)s + 4; }
extern "C" HRESULT WINAPI IDirectSoundStream_FlushEx(LPDIRECTSOUNDSTREAM s, REFERENCE_TIME t, DWORD f)
{ g_sink = (int)t + f; g_fp(); return (HRESULT)s + 5; }
extern "C" HRESULT WINAPI XWmaDecoderCreateMediaObject(LPCWMAXMODECODERPARAMETERS p, XWmaFileMediaObject **o)
{ g_escape = (void *)p; g_escape = o; g_fp(); *o = (XWmaFileMediaObject *)g_escape; return 0; }
extern "C" HANDLE WINAPI XFindFirstSoundtrack(PXSOUNDTRACK_DATA d)
{ g_escape = d; g_fp(); d->uSongCount = g_sink; return (HANDLE)g_escape; }
extern "C" BOOL WINAPI XFindNextSoundtrack(HANDLE h, PXSOUNDTRACK_DATA d)
{ g_escape = d; g_fp(); d->uSongCount = g_sink; return (BOOL)h; }
extern "C" BOOL WINAPI XFindClose(HANDLE h) { g_sink = (int)h; g_fp(); return 1; }
PIN_FUNC(DirectSoundCreateStream);
PIN_FUNC(IDirectSoundStream_SetMixBins);
PIN_FUNC(IDirectSoundStream_SetMixBinVolumes);
PIN_FUNC(IDirectSoundStream_SetHeadroom);
PIN_FUNC(IDirectSoundStream_SetVolume);
PIN_FUNC(IDirectSoundStream_Pause);
PIN_FUNC(IDirectSoundStream_FlushEx);
PIN_FUNC(XWmaDecoderCreateMediaObject);
PIN_FUNC(XFindFirstSoundtrack);
PIN_FUNC(XFindNextSoundtrack);
PIN_FUNC(XFindClose);

// 0x1B3E20 CDvdDevice::OpenSong: this=EDI, soundtrack and song on the stack, ret 8.
CFile *CDvdDevice::OpenSong(DWORD soundtrack, UINT song)
{
    CONV_STACK(soundtrack);
    CONV_STACK(song);
    int busy = g_nextB;
    g_fp();
    g_sink = (int)m_files + (int)m_next + busy;
    g_fp();
    g_sink = (int)m_files + busy;
    g_fp();
    g_sink = busy + 1;
    g_fp();
    g_sink = busy + 2;
    return (CFile *)((int)m_next + soundtrack + song + busy);
}

// 0x153660 CMusicPlayer::NextSong: this=EAX, returns the song; uses EBX/ESI/EDI internally.
volatile int g_nextA;
int CMusicPlayer::NextSong()
{
    int r = *(int *)((char *)this + 0x548);
    g_fp();
    return r + g_nextA;
}

struct CMusicPlayerView { char pad[8]; CMusicStream stream; };
extern "C" __declspec(dllexport) void HarnessEntry(CSoundtrackInfo *info, int index, CMusicSongId *id, int k)
{
    CMusicStream *s = (CMusicStream *)((char *)&g_musicPlayer + 8);
    s->Init();                          // 0x152E8A
    s->Update();                        // 0x153036: lea ecx,[edi+8]; jmp
    s->Stop();                          // 0x16D27: mov esi,0x4115F0
    s->Resume();                        // 0x84B02
    g_musicPlayer.LoadSoundtrack(index, (CMusicPreset *)info);   // 0x84B51
    if (s->Play(id, k, index))          // 0x15364C
        g_sink++;
}
