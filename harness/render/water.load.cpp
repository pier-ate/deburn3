// Globals and callees of LoadWaterTextures (0x40820): the real CTexDict::Find 0x2DDF0 (dictionary in ESI); the
// XGRPH functions are stand-ins, because the real library objects crash this TU's harness link (LNK1000). They need
// <xgraphics.h>: without its extern "C" declarations the library's own were pulled in.
#include "../../src/track/track_006.cpp"
#include <xtl.h>
#include <xgraphics.h>
#include "core/loadqueue.h"

static void (*volatile g_loadFp)();
static const void *volatile g_loadSink;
static volatile DWORD g_loadSinkN;

CTexDict *g_hudTextures;
CFileDevice *g_fileDevice;
void *volatile g_pinLoad[] = { &g_hudTextures, &g_fileDevice };

// 0x3613E0: format in EAX. The library's body, a leaf that writes no memory (its caller 0x40820 depends on it).
__declspec(noinline) DWORD WINAPI XGBytesPerPixelFromFormat(D3DFORMAT f)
{
    switch ((DWORD)f) {
    case 0: case 1: case 11: case 14: case 15: case 19: case 25: case 27: case 31:
        return 1;
    case 2: case 3: case 4: case 5: case 16: case 17: case 22: case 23: case 26: case 28: case 29: case 32: case 39:
    case 40: case 41: case 44: case 45: case 48: case 49: case 50: case 53: case 55: case 56: case 57: case 61: case 62:
        return 2;
    case 6: case 7: case 18: case 30: case 36: case 37: case 42: case 43: case 46: case 47: case 51: case 58: case 59:
    case 60: case 63: case 64: case 65:
        return 4;
    }
    return 0;
}
// 0x361454: called from RenderWare's native code too, so all arguments stay on the stack.
VOID WINAPI XGSwizzleRect(LPCVOID src, DWORD pitch, LPCRECT r, LPVOID dst, DWORD w, DWORD h, CONST LPPOINT pt, DWORD bpp)
{
    g_loadSink = src;
    g_loadSinkN = pitch;
    g_loadSink = r;
    g_loadSink = dst;
    g_loadSinkN = w;
    g_loadSinkN = h;
    g_loadSink = pt;
    g_loadSinkN = bpp;
    g_loadFp();
}
void *volatile g_pinSwizzle = (void *)&XGSwizzleRect;
