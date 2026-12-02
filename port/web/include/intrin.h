// deburn3 web build: the MSVC <intrin.h> names the port uses. __rdtsc becomes a nanosecond counter
// (port/web/platform/crt.cpp; only RenderWare's two timer hooks read it, port/xbeleaves/misc.cpp).
#pragma once
#include <xmmintrin.h>
#include <emmintrin.h>
#ifdef __cplusplus
extern "C" {
#endif
unsigned long long __rdtsc(void);
#ifdef __cplusplus
}
#endif
// No frame-pointer chain to walk on WebAssembly: frame walkers (port/xd3d/draw.cpp's B3_TRACETEX) see an empty one
static void *const s_portNoFrames[4] = {0, 0, 0, 0};
#define _AddressOfReturnAddress() ((void *)(s_portNoFrames + 1))
#define _ReturnAddress() ((void *)0)
