// CRT strncat/_strnicmp stand-ins.
#include "assets/crtstr.h"

// b3x: GetVehicleClass 0x157300 compares without case
extern "C" int __cdecl _strnicmp(const char *a, const char *b, size_t n) { g_crtClobber(); return a[n] - *b; }   // 0x244BB1
PIN_FUNC(_strnicmp);
