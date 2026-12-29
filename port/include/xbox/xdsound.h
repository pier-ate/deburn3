// PC-port shim: the Xbox's DirectSound streams and WMA decoder as the game uses them (Xbox layouts; implemented by
// port/audio). Not the Windows DirectSound API. The sound buffers, which only RenderWare Audio uses, are in <dsound.h>
// beside this folder. RenderWare's C files take the types and the flat functions; the C++ objects are for the game.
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
// the bins behind the six speakers
#define DSMIXBIN_XTLK_FRONT_LEFT 6
#define DSMIXBIN_XTLK_FRONT_RIGHT 7
#define DSMIXBIN_XTLK_BACK_LEFT 8
#define DSMIXBIN_XTLK_BACK_RIGHT 9
#define DSMIXBIN_3D_FRONT_LEFT DSMIXBIN_XTLK_FRONT_LEFT
#define DSMIXBIN_3D_FRONT_RIGHT DSMIXBIN_XTLK_FRONT_RIGHT
#define DSMIXBIN_3D_BACK_LEFT DSMIXBIN_XTLK_BACK_LEFT
#define DSMIXBIN_3D_BACK_RIGHT DSMIXBIN_XTLK_BACK_RIGHT
#define DSMIXBIN_I3DL2 10
#define DSMIXBIN_FXSEND_0 11
#define DSMIXBIN_FXSEND_1 12
#define DSMIXBIN_FXSEND_2 13
#define DSMIXBIN_FXSEND_3 14
#define DSMIXBIN_FXSEND_4 15
#define DSMIXBIN_FXSEND_5 16
#define DSMIXBIN_FXSEND_6 17
#define DSMIXBIN_FXSEND_7 18
#define DSMIXBIN_FXSEND_8 19
#define DSMIXBIN_FXSEND_9 20
#define DSMIXBIN_FXSEND_10 21
#define DSMIXBIN_FXSEND_11 22
#define DSMIXBIN_FXSEND_12 23
#define DSMIXBIN_FXSEND_13 24
#define DSMIXBIN_FXSEND_14 25
#define DSMIXBIN_FXSEND_15 26
#define DSMIXBIN_FXSEND_16 27
#define DSMIXBIN_FXSEND_17 28
#define DSMIXBIN_FXSEND_18 29
#define DSMIXBIN_FXSEND_19 30
#define DSMIXBIN_SUBMIX 31
#define DSMIXBIN_COUNT 32
#define DSMIXBIN_ASSIGNMENT_MAX 8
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

// what a WMA file says of itself (RenderWare Audio's xbox/rwawmasource.c)
#pragma pack(push, 1)
typedef struct _WMAXMOFileContDesc {
    WORD wTitleLength, wAuthorLength, wCopyrightLength, wDescriptionLength, wRatingLength;
    WCHAR *pTitle, *pAuthor, *pCopyright, *pDescription, *pRating;
} WMAXMOFileContDesc;
#pragma pack(pop)

typedef struct XWmaFileMediaObject XWmaFileMediaObject;
typedef struct IDirectSoundStream IDirectSoundStream, *LPDIRECTSOUNDSTREAM;

#ifdef __cplusplus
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
#endif
HRESULT WINAPI XWmaDecoderCreateMediaObject(LPCWMAXMODECODERPARAMETERS pParameters, XWmaFileMediaObject **ppMediaObject);
HRESULT WINAPI WmaCreateInMemoryDecoderEx(LPFNWMAXMODATACALLBACK pfnCallback, LPVOID pvContext, DWORD dwYieldRate,
                                          LPWAVEFORMATEX pwfxCompressed, XWmaFileMediaObject **ppMediaObject);
// for RenderWare Audio's WMA streams, which this game does not have (port/audio/dsbuffer.cpp)
HRESULT WINAPI WmaCreateDecoderEx(LPCSTR name, HANDLE file, BOOL async, DWORD lookahead, DWORD maxPackets, DWORD yieldRate,
                                  LPWAVEFORMATEX format, XWmaFileMediaObject **out);
ULONG WINAPI XWmaFileMediaObject_Release(XWmaFileMediaObject *p);
HRESULT WINAPI XWmaFileMediaObject_GetStatus(XWmaFileMediaObject *p, LPDWORD status);
HRESULT WINAPI XWmaFileMediaObject_Process(XWmaFileMediaObject *p, LPCXMEDIAPACKET in, LPCXMEDIAPACKET out);
HRESULT WINAPI XWmaFileMediaObject_Flush(XWmaFileMediaObject *p);
HRESULT WINAPI XWmaFileMediaObject_GetLength(XWmaFileMediaObject *p, LPDWORD length);
HRESULT WINAPI XWmaFileMediaObject_GetFileHeader(XWmaFileMediaObject *p, WMAXMOFileHeader *header);
HRESULT WINAPI XWmaFileMediaObject_GetFileContentDescription(XWmaFileMediaObject *p, WMAXMOFileContDesc *texts);
HRESULT WINAPI XWmaFileMediaObject_SeekToTime(XWmaFileMediaObject *p, DWORD time, LPDWORD actual);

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
#ifdef __cplusplus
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
#endif
