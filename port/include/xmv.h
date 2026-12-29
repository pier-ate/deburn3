// PC-port shim for the XDK's <xmv.h>: the XMV video decoder interface (implemented by port/platform).
#pragma once
#include <xtl.h>

typedef enum _XMVRESULT { XMV_NOFRAME, XMV_NEWFRAME, XMV_ENDOFFILE, XMV_FAIL, XMV_FORCELONG = 0xFFFFFFFF } XMVRESULT;

typedef struct _XMVVIDEO_DESC {
    DWORD Width;
    DWORD Height;
    DWORD FramesPerSecond;
    DWORD AudioStreamCount;
} XMVVIDEO_DESC;

struct XMVDecoder;

// XMVDecoder_CreateDecoderForFile's Flags
#define XMVFLAG_UNSYNCHRONIZED_PLAYBACK 0x00000001
#define XMVFLAG_FULL_LOOP 0x00000002

extern "C" {
HRESULT __stdcall XMVDecoder_CreateDecoderForFile(DWORD Flags, LPCSTR szFileName, XMVDecoder **ppDecoder);
void __stdcall XMVDecoder_CloseDecoder(XMVDecoder *pDecoder);
void __stdcall XMVDecoder_TerminateImmediately(XMVDecoder *pDecoder);
void __stdcall XMVDecoder_GetVideoDescriptor(XMVDecoder *pDecoder, XMVVIDEO_DESC *pVideoDescriptor);
HRESULT __stdcall XMVDecoder_GetNextFrame(XMVDecoder *pDecoder, D3DSurface *pSurface, XMVRESULT *pResult,
                                          DWORD *pTimeOfFrame);
}
