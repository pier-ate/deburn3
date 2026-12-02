// deburn3 web build: MSVC's delay-load helper. The native build delay-loads b3wma.dll / b3xmv.dll (FFmpeg's WMA and
// WMV2 decoders); the web build links the same FFmpeg sources in statically (tools/webbuild.py ffmpeg_units), so
// the "DLL" is always there.
#pragma once
#include <windows.h>
static inline HRESULT __HrLoadAllImportsForDll(const char *) { return S_OK; }
