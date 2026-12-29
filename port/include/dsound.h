// PC-port shim for the XDK's <dsound.h>: the Xbox's DirectSound device and sound buffers, as RenderWare Audio
// (src/renderware/audio) uses them. Xbox names, values and layouts; implemented by port/audio/dsbuffer.cpp on the port's
// mixer. For C and C++. The streams that the game itself uses are in xbox/xdsound.h.
#pragma once

#include <xtl.h>

#define WAVE_FORMAT_XBOX_ADPCM 0x0069

#pragma pack(push, 1)
typedef struct xbox_adpcmwaveformat_tag {
    WAVEFORMATEX wfx;
    WORD wSamplesPerBlock;   // 64
} XBOXADPCMWAVEFORMAT;
#pragma pack(pop)

// speaker configuration (XGetAudioFlags)
#define XC_AUDIO_FLAGS_ENABLE_AC3 0x00010000
#define DSSPEAKER_STEREO XC_AUDIO_FLAGS_STEREO
#define DSSPEAKER_MONO XC_AUDIO_FLAGS_MONO
#define DSSPEAKER_SURROUND XC_AUDIO_FLAGS_SURROUND
#define DSSPEAKER_ENABLE_AC3 XC_AUDIO_FLAGS_ENABLE_AC3
#define DSSPEAKER_BASIC(c) ((DWORD)(c) & 0x0000FFFF)

// buffers
#define DSBCAPS_CTRL3D 0x00000010
#define DSBCAPS_MIXIN 0x00002000
#define DSBCAPS_MUTE3DATMAXDISTANCE 0x00020000
#define DSBCAPS_FXIN 0x00080000
#define DSBPLAY_LOOPING 0x00000001
#define DSBPLAY_FROMSTART 0x00000002
#define DSBSTATUS_PLAYING 0x00000001
#define DSBSTATUS_LOOPING 0x00000004
#define DSBFREQUENCY_MIN 188
#define DSBFREQUENCY_MAX 191983
#define DSBHEADROOM_DEFAULT_2D 600
#define DSBPITCH_MIN (-32767)
#define DSBPITCH_MAX 8191
#define DSERR_INVALIDPARAM E_INVALIDARG

#define DS3D_IMMEDIATE 0x00000000
#define DS3D_DEFERRED 0x00000001
#define DS3D_DEFAULTCONEANGLE 360
#define DSFX_IMMEDIATE 0x00000000
#define DSFX_DEFERRED 0x00000001

// mix bins behind the six speakers (xbox/xdsound.h has those)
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

#define DSMIXBINVOLUMEPAIRS_DEFAULT_4CHANNEL                                                                           \
    {DSMIXBIN_FRONT_LEFT, 0}, {DSMIXBIN_FRONT_RIGHT, 0}, {DSMIXBIN_BACK_LEFT, 0}, {DSMIXBIN_BACK_RIGHT, 0}
#define DSMIXBINVOLUMEPAIRS_DEFAULT_6CHANNEL                                                                           \
    {DSMIXBIN_FRONT_LEFT, 0}, {DSMIXBIN_FRONT_RIGHT, 0}, {DSMIXBIN_FRONT_CENTER, 0}, {DSMIXBIN_LOW_FREQUENCY, 0},       \
        {DSMIXBIN_BACK_LEFT, 0}, {DSMIXBIN_BACK_RIGHT, 0}
#define DSMIXBINVOLUMEPAIRS_REQUIRED_3D                                                                                \
    {DSMIXBIN_3D_FRONT_LEFT, 0}, {DSMIXBIN_3D_BACK_LEFT, 0}, {DSMIXBIN_3D_FRONT_RIGHT, 0}, {DSMIXBIN_3D_BACK_RIGHT, 0}
#define DSMIXBINVOLUMEPAIRS_DEFAULT_3D DSMIXBINVOLUMEPAIRS_REQUIRED_3D, {DSMIXBIN_I3DL2, 0}

typedef struct _DSBUFFERDESC {
    DWORD dwSize;
    DWORD dwFlags;            // DSBCAPS_*
    DWORD dwBufferBytes;
    LPWAVEFORMATEX lpwfxFormat;
    LPCDSMIXBINS lpMixBins;
    DWORD dwInputMixBin;      // DSBCAPS_FXIN only
} DSBUFFERDESC;
typedef const DSBUFFERDESC *LPCDSBUFFERDESC;

typedef struct _DSVECTOR { FLOAT x, y, z; } DSVECTOR;   // the XDK has D3DXVECTOR3 here

typedef struct _DS3DBUFFER {
    DWORD dwSize;
    DSVECTOR vPosition;
    DSVECTOR vVelocity;
    DWORD dwInsideConeAngle;
    DWORD dwOutsideConeAngle;
    DSVECTOR vConeOrientation;
    LONG lConeOutsideVolume;
    FLOAT flMinDistance;
    FLOAT flMaxDistance;
    DWORD dwMode;
    FLOAT flDistanceFactor;
    FLOAT flRolloffFactor;
    FLOAT flDopplerFactor;
} DS3DBUFFER;                 // 0x4C
typedef const DS3DBUFFER *LPCDS3DBUFFER;

typedef struct _DSI3DL2OBSTRUCTION { LONG lHFLevel; FLOAT flLFRatio; } DSI3DL2OBSTRUCTION, DSI3DL2OCCLUSION;

typedef struct _DSI3DL2BUFFER {
    LONG lDirect, lDirectHF, lRoom, lRoomHF;
    FLOAT flRoomRolloffFactor;
    DSI3DL2OBSTRUCTION Obstruction;
    DSI3DL2OCCLUSION Occlusion;
} DSI3DL2BUFFER;
typedef const DSI3DL2BUFFER *LPCDSI3DL2BUFFER;

typedef struct _DSI3DL2LISTENER {
    LONG lRoom, lRoomHF;
    FLOAT flRoomRolloffFactor, flDecayTime, flDecayHFRatio;
    LONG lReflections;
    FLOAT flReflectionsDelay;
    LONG lReverb;
    FLOAT flReverbDelay, flDiffusion, flDensity, flHFReference;
} DSI3DL2LISTENER;
typedef const DSI3DL2LISTENER *LPCDSI3DL2LISTENER;

typedef struct _DSOUTPUTLEVELS { DWORD levels[16]; } DSOUTPUTLEVELS, *LPDSOUTPUTLEVELS;   // peaks and RMS values

typedef struct _DSEFFECTMAP {
    LPVOID lpvCodeSegment;
    DWORD dwCodeSize;
    LPVOID lpvStateSegment;
    DWORD dwStateSize;
    LPVOID lpvYMemorySegment;
    DWORD dwYMemorySize;
    LPVOID lpvScratchSegment;
    DWORD dwScratchSize;
} DSEFFECTMAP;
typedef struct _DSEFFECTIMAGEDESC {
    DWORD dwEffectCount;
    DWORD dwTotalScratchSize;
    DSEFFECTMAP aEffectMaps[1];
} DSEFFECTIMAGEDESC, *LPDSEFFECTIMAGEDESC;
typedef struct _DSEFFECTIMAGELOC { DWORD dwI3DL2ReverbIndex, dwCrosstalkIndex; } DSEFFECTIMAGELOC;
typedef const DSEFFECTIMAGELOC *LPCDSEFFECTIMAGELOC;

typedef struct IDirectSound IDirectSound, *LPDIRECTSOUND;
typedef struct IDirectSoundBuffer IDirectSoundBuffer, *LPDIRECTSOUNDBUFFER;

#ifdef __cplusplus
extern "C" {
#endif
HRESULT WINAPI DirectSoundCreate(LPGUID device, LPDIRECTSOUND *out, void *outer);
void WINAPI DirectSoundDoWork(void);
void WINAPI DirectSoundUseLightHRTF(void);

ULONG WINAPI IDirectSound_Release(LPDIRECTSOUND ds);
HRESULT WINAPI IDirectSound_CreateSoundBuffer(LPDIRECTSOUND ds, LPCDSBUFFERDESC desc, LPDIRECTSOUNDBUFFER *out, void *outer);
HRESULT WINAPI IDirectSound_GetSpeakerConfig(LPDIRECTSOUND ds, LPDWORD config);
HRESULT WINAPI IDirectSound_DownloadEffectsImage(LPDIRECTSOUND ds, LPCVOID image, DWORD size, LPCDSEFFECTIMAGELOC loc,
                                                 LPDSEFFECTIMAGEDESC *desc);
HRESULT WINAPI IDirectSound_GetEffectData(LPDIRECTSOUND ds, DWORD effect, DWORD offset, LPVOID data, DWORD size);
HRESULT WINAPI IDirectSound_SetEffectData(LPDIRECTSOUND ds, DWORD effect, DWORD offset, LPCVOID data, DWORD size, DWORD apply);
HRESULT WINAPI IDirectSound_CommitEffectData(LPDIRECTSOUND ds);
HRESULT WINAPI IDirectSound_EnableHeadphones(LPDIRECTSOUND ds, BOOL enabled);
HRESULT WINAPI IDirectSound_SetOrientation(LPDIRECTSOUND ds, FLOAT xf, FLOAT yf, FLOAT zf, FLOAT xt, FLOAT yt, FLOAT zt, DWORD apply);
HRESULT WINAPI IDirectSound_SetPosition(LPDIRECTSOUND ds, FLOAT x, FLOAT y, FLOAT z, DWORD apply);
HRESULT WINAPI IDirectSound_SetVelocity(LPDIRECTSOUND ds, FLOAT x, FLOAT y, FLOAT z, DWORD apply);
HRESULT WINAPI IDirectSound_SetDistanceFactor(LPDIRECTSOUND ds, FLOAT factor, DWORD apply);
HRESULT WINAPI IDirectSound_SetDopplerFactor(LPDIRECTSOUND ds, FLOAT factor, DWORD apply);
HRESULT WINAPI IDirectSound_SetRolloffFactor(LPDIRECTSOUND ds, FLOAT factor, DWORD apply);
HRESULT WINAPI IDirectSound_SetI3DL2Listener(LPDIRECTSOUND ds, LPCDSI3DL2LISTENER listener, DWORD apply);
HRESULT WINAPI IDirectSound_CommitDeferredSettings(LPDIRECTSOUND ds);
HRESULT WINAPI IDirectSound_GetOutputLevels(LPDIRECTSOUND ds, LPDSOUTPUTLEVELS levels, BOOL reset);

ULONG WINAPI IDirectSoundBuffer_Release(LPDIRECTSOUNDBUFFER b);
HRESULT WINAPI IDirectSoundBuffer_SetFormat(LPDIRECTSOUNDBUFFER b, LPCWAVEFORMATEX format);
HRESULT WINAPI IDirectSoundBuffer_SetFrequency(LPDIRECTSOUNDBUFFER b, DWORD frequency);
HRESULT WINAPI IDirectSoundBuffer_SetVolume(LPDIRECTSOUNDBUFFER b, LONG volume);
HRESULT WINAPI IDirectSoundBuffer_SetHeadroom(LPDIRECTSOUNDBUFFER b, DWORD headroom);
HRESULT WINAPI IDirectSoundBuffer_SetOutputBuffer(LPDIRECTSOUNDBUFFER b, LPDIRECTSOUNDBUFFER output);
HRESULT WINAPI IDirectSoundBuffer_SetMixBins(LPDIRECTSOUNDBUFFER b, LPCDSMIXBINS bins);
HRESULT WINAPI IDirectSoundBuffer_SetMixBinVolumes(LPDIRECTSOUNDBUFFER b, LPCDSMIXBINS bins);
HRESULT WINAPI IDirectSoundBuffer_SetAllParameters(LPDIRECTSOUNDBUFFER b, LPCDS3DBUFFER parameters, DWORD apply);
HRESULT WINAPI IDirectSoundBuffer_SetRolloffCurve(LPDIRECTSOUNDBUFFER b, const FLOAT *points, DWORD count, DWORD apply);
HRESULT WINAPI IDirectSoundBuffer_SetI3DL2Source(LPDIRECTSOUNDBUFFER b, LPCDSI3DL2BUFFER source, DWORD apply);
HRESULT WINAPI IDirectSoundBuffer_Play(LPDIRECTSOUNDBUFFER b, DWORD reserved1, DWORD reserved2, DWORD flags);
HRESULT WINAPI IDirectSoundBuffer_StopEx(LPDIRECTSOUNDBUFFER b, REFERENCE_TIME time, DWORD flags);
HRESULT WINAPI IDirectSoundBuffer_SetPlayRegion(LPDIRECTSOUNDBUFFER b, DWORD start, DWORD length);
HRESULT WINAPI IDirectSoundBuffer_SetLoopRegion(LPDIRECTSOUNDBUFFER b, DWORD start, DWORD length);
HRESULT WINAPI IDirectSoundBuffer_GetStatus(LPDIRECTSOUNDBUFFER b, LPDWORD status);
HRESULT WINAPI IDirectSoundBuffer_GetCurrentPosition(LPDIRECTSOUNDBUFFER b, LPDWORD play, LPDWORD write);
HRESULT WINAPI IDirectSoundBuffer_SetCurrentPosition(LPDIRECTSOUNDBUFFER b, DWORD play);
HRESULT WINAPI IDirectSoundBuffer_SetBufferData(LPDIRECTSOUNDBUFFER b, LPVOID data, DWORD size);
#ifdef __cplusplus
}
#endif
