// CRT string functions the game links from the (non-LTCG) C runtime: standard cdecl, clobbering
// EAX/ECX/EDX. Pinned so LTCG keeps the declared convention. Include from one stand-in file only.
#ifndef HARNESS_ASSETS_CRTSTR_H
#define HARNESS_ASSETS_CRTSTR_H

#include <string.h>
#include "common/pin.h"

static void (*volatile g_crtClobber)();

extern "C" {
char *__cdecl strncat(char *dst, const char *src, size_t n) { g_crtClobber(); dst[n] = *src; return dst; }   // 0x243C60
int   __cdecl strncmp(const char *a, const char *b, size_t n) { g_crtClobber(); return a[n] - *b; }          // 0x2439B0
}
PIN_FUNC(strncat);
PIN_FUNC(strncmp);

// GetVehicleClass 0x157300 compares without case. CRTSTR_NO_STRNICMP: the harness has its own stand-in.
#ifndef CRTSTR_NO_STRNICMP
extern "C" int __cdecl _strnicmp(const char *a, const char *b, size_t n) { g_crtClobber(); return a[n] - *b; }   // 0x244BB1
PIN_FUNC(_strnicmp);
#endif



// 64-bit helpers used by CgsIDToString (valuedb_001), as in harness/cg1/valuedb/valuedb_001.drv.cpp.
extern "C" __declspec(naked) void _aulldvrm()
{
    __asm {
        mov eax, [esp + 4]
        mov edx, [esp + 8]
        mov ecx, eax
        xor ebx, ebx
        ret 16
    }
}
extern "C" __declspec(naked) void _allmul()
{
    __asm {
        mov eax, [esp + 4]
        mul dword ptr [esp + 12]
        ret 16
    }
}
#endif
