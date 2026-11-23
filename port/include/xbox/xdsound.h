// PC-port shim: Xbox DirectSound stream declarations the game uses (Xbox layouts; implemented by port/audio).
// Not the Windows DirectSound API.
#pragma once

#include <windows.h>
#include <mmsystem.h>   // WAVEFORMATEX, WAVE_FORMAT_PCM

typedef LONGLONG REFERENCE_TIME, *PREFERENCE_TIME;

typedef struct _DSMIXBINVOLUMEPAIR { DWORD dwMixBin; LONG lVolume; } DSMIXBINVOLUMEPAIR, *LPDSMIXBINVOLUMEPAIR;
typedef const DSMIXBINVOLUMEPAIR *LPCDSMIXBINVOLUMEPAIR;
typedef struct _DSMIXBINS { DWORD dwMixBinCount; LPCDSMIXBINVOLUMEPAIR lpMixBinVolumePairs; } DSMIXBINS, *LPDSMIXBINS;
typedef const DSMIXBINS *LPCDSMIXBINS;

#define DSMIXBIN_FRONT_LEFT 0
#define DSMIXBIN_FRONT_RIGHT 1
#define DSMIXBIN_FRONT_CENTER 2
#define DSMIXBIN_LOW_FREQUENCY 3
#define DSMIXBIN_BACK_LEFT 4
#define DSMIXBIN_BACK_RIGHT 5
#define DSBVOLUME_MIN (-10000)

typedef struct _XMEDIAPACKET {
    LPVOID pvBuffer;
    DWORD dwMaxSize;
    LPDWORD pdwCompletedSize;
    LPDWORD pdwStatus;
    union { HANDLE hCompletionEvent; LPVOID pContext; };
    PREFERENCE_TIME prtTimestamp;
} XMEDIAPACKET, *PXMEDIAPACKET, *LPXMEDIAPACKET;
typedef const XMEDIAPACKET *LPCXMEDIAPACKET;

#define XMEDIAPACKET_STATUS_PENDING E_PENDING
#define XMO_STATUSF_ACCEPT_INPUT_DATA 0x00000001
#define XMO_STATUSF_ACCEPT_OUTPUT_DATA 0x00000002

typedef VOID(CALLBACK *LPFNXMEDIAOBJECTCALLBACK)(LPVOID pStreamContext, LPVOID pPacketContext, DWORD dwStatus);

typedef struct _DSSTREAMDESC {
    DWORD dwFlags;
    DWORD dwMaxAttachedPackets;
    LPWAVEFORMATEX lpwfxFormat;
    LPFNXMEDIAOBJECTCALLBACK lpfnCallback;
    LPVOID lpvContext;
    LPCDSMIXBINS lpMixBins;
} DSSTREAMDESC, *LPDSSTREAMDESC;
typedef const DSSTREAMDESC *LPCDSSTREAMDESC;

#define DSSTREAMPAUSE_RESUME 0x00000000
#define DSSTREAMPAUSE_PAUSE 0x00000001
#define DSSTREAMFLUSHEX_ASYNC 0x00000001
#define DSSTREAMFLUSHEX_ENVELOPE 0x00000002

// WMA decoder media object (EA Trax / movie soundtracks), implemented by port/audio.
typedef struct _WMAXMOFileHeader {
    DWORD dwVersion, dwSampleRate, dwNumChannels, dwDuration, dwBitrate;
} WMAXMOFileHeader;
typedef struct _WMAXMODECODERPARAMETERS {
    LPCSTR pszFileName;
    HANDLE hFile;
    DWORD dwFileOffset;
    DWORD dwLookaheadBufferSize;
} WMAXMODECODERPARAMETERS, *LPWMAXMODECODERPARAMETERS;
typedef const WMAXMODECODERPARAMETERS *LPCWMAXMODECODERPARAMETERS;
typedef DWORD(CALLBACK *LPFNWMAXMODATACALLBACK)(LPVOID pvContext, DWORD dwOffset, DWORD dwByteCount, LPVOID *ppvData);

struct XWmaFileMediaObject {
    virtual ULONG __stdcall AddRef() = 0;
    virtual ULONG __stdcall Release() = 0;
    virtual HRESULT __stdcall GetInfo(void *pInfo) = 0;
    virtual HRESULT __stdcall GetStatus(LPDWORD pdwStatus) = 0;
    virtual HRESULT __stdcall Process(LPCXMEDIAPACKET pInputPacket, LPCXMEDIAPACKET pOutputPacket) = 0;
    virtual HRESULT __stdcall Discontinuity() = 0;
    virtual HRESULT __stdcall Flush() = 0;
    virtual HRESULT __stdcall Seek(LONG lOffset, DWORD dwOrigin, LPDWORD pdwAbsolute) = 0;
    virtual HRESULT __stdcall GetLength(LPDWORD pdwLength) = 0;
    virtual VOID __stdcall DoWork() = 0;
    virtual HRESULT __stdcall GetFileHeader(WMAXMOFileHeader *pFileHeader) = 0;
};

extern "C" {
HRESULT WINAPI XWmaDecoderCreateMediaObject(LPCWMAXMODECODERPARAMETERS pParameters, XWmaFileMediaObject **ppMediaObject);
HRESULT WINAPI WmaCreateInMemoryDecoderEx(LPFNWMAXMODATACALLBACK pfnCallback, LPVOID pvContext, DWORD dwYieldRate,
                                          LPWAVEFORMATEX pwfxCompressed, XWmaFileMediaObject **ppMediaObject);
}

struct IDirectSoundStream;
typedef IDirectSoundStream *LPDIRECTSOUNDSTREAM;

extern "C" {
HRESULT WINAPI DirectSoundCreateStream(LPCDSSTREAMDESC pdssd, LPDIRECTSOUNDSTREAM *ppStream);
ULONG WINAPI IDirectSoundStream_Release(LPDIRECTSOUNDSTREAM pStream);
HRESULT WINAPI IDirectSoundStream_GetStatus(LPDIRECTSOUNDSTREAM pStream, LPDWORD pdwStatus);
HRESULT WINAPI IDirectSoundStream_Process(LPDIRECTSOUNDSTREAM pStream, LPCXMEDIAPACKET pInputPacket,
                                          LPCXMEDIAPACKET pOutputPacket);
HRESULT WINAPI IDirectSoundStream_Discontinuity(LPDIRECTSOUNDSTREAM pStream);
HRESULT WINAPI IDirectSoundStream_SetFormat(LPDIRECTSOUNDSTREAM pStream, LPCWAVEFORMATEX pwfxFormat);
HRESULT WINAPI IDirectSoundStream_SetVolume(LPDIRECTSOUNDSTREAM pStream, LONG lVolume);
HRESULT WINAPI IDirectSoundStream_SetHeadroom(LPDIRECTSOUNDSTREAM pStream, DWORD dwHeadroom);
HRESULT WINAPI IDirectSoundStream_SetMixBins(LPDIRECTSOUNDSTREAM pStream, LPCDSMIXBINS pMixBins);
HRESULT WINAPI IDirectSoundStream_SetMixBinVolumes(LPDIRECTSOUNDSTREAM pStream, LPCDSMIXBINS pMixBins);
HRESULT WINAPI IDirectSoundStream_Pause(LPDIRECTSOUNDSTREAM pStream, DWORD dwPause);
HRESULT WINAPI IDirectSoundStream_PauseEx(LPDIRECTSOUNDSTREAM pStream, REFERENCE_TIME rtTimestamp, DWORD dwPause);
HRESULT WINAPI IDirectSoundStream_FlushEx(LPDIRECTSOUNDSTREAM pStream, REFERENCE_TIME rtTimeStamp, DWORD dwFlags);
}

// The XDK's C++ view: inline methods forwarding to the flat functions (the object itself is port/audio's).
struct IDirectSoundStream {
    ULONG Release() { return IDirectSoundStream_Release(this); }
    HRESULT GetStatus(LPDWORD pdwStatus) { return IDirectSoundStream_GetStatus(this, pdwStatus); }
    HRESULT Process(LPCXMEDIAPACKET in, LPCXMEDIAPACKET out) { return IDirectSoundStream_Process(this, in, out); }
    HRESULT Discontinuity() { return IDirectSoundStream_Discontinuity(this); }
    HRESULT SetMixBins(LPCDSMIXBINS p) { return IDirectSoundStream_SetMixBins(this, p); }
    HRESULT SetMixBinVolumes(LPCDSMIXBINS p) { return IDirectSoundStream_SetMixBinVolumes(this, p); }
    HRESULT SetHeadroom(DWORD h) { return IDirectSoundStream_SetHeadroom(this, h); }
    HRESULT SetVolume(LONG v) { return IDirectSoundStream_SetVolume(this, v); }
    HRESULT Pause(DWORD p) { return IDirectSoundStream_Pause(this, p); }
};
