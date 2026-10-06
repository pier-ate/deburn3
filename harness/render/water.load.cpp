#include "common/pin.h"
// Stand-ins for LoadWaterTextures (0x40820): the CRT, file device, texture dictionary and the
// d3d8ltcg.lib texture accessors it inlines. NOT a convention-faithful set (the function is not
// checkable in this TU's harness); they exist so the TU links.
#include <xtl.h>
#include <stdio.h>
#include <stdlib.h>
#include "track/texdict.h"
#include "core/loadqueue.h"

static void (*volatile g_loadFp)();
static const void *volatile g_loadSink;

CTexDict *g_hudTextures;
CFileDevice *g_fileDevice;
void *volatile g_pinLoad[] = { &g_hudTextures, &g_fileDevice };

CTexture *CTexDict::Find(const char *name) { ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */ g_loadSink = name; g_loadFp(); return (CTexture *)g_loadSink; }
CFile *CFileDevice::OpenFile(const char *path, unsigned int flags) { g_loadSink = path; g_loadFp(); return (CFile *)g_loadSink; }
extern "C" void WINAPI D3DTexture_LockRect(D3DTexture *t, UINT level, D3DLOCKED_RECT *lr, CONST RECT *r, DWORD flags)
{
    g_loadSink = t;
    lr->pBits = (void *)g_loadSink;
    g_loadFp();
}
extern "C" void WINAPI D3DTexture_GetLevelDesc(D3DTexture *t, UINT level, D3DSURFACE_DESC *desc)
{
    g_loadSink = t;
    desc->Width = level;
    g_loadFp();
}
// XGRPH (xgraphicsltcg.lib in the real build; the real objects crash the linker in this TU).
DWORD WINAPI XGBytesPerPixelFromFormat(D3DFORMAT f) { g_loadSink = (const void *)f; g_loadFp(); return (DWORD)g_loadSink; }
VOID WINAPI XGSwizzleRect(LPCVOID src, DWORD pitch, LPCRECT r, LPVOID dst, DWORD w, DWORD h, CONST LPPOINT pt, DWORD bpp)
{
    g_loadSink = src;
    g_loadSink = dst;
    g_loadFp();
}

extern "C" int __cdecl _snprintf(char *buf, size_t n, const char *fmt, ...) { g_loadSink = buf; g_loadSink = fmt; g_loadFp(); return 0; }
extern "C" void __cdecl free(void *p) { g_loadSink = p; g_loadFp(); }
extern "C" void *__cdecl malloc(size_t n) { g_loadFp(); return (void *)g_loadSink; }
