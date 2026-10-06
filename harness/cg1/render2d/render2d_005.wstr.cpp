// Stand-ins for src/cg1/render2d/render2d_005.cpp (p292_cg1: 0x1C4030).
#include "cg1/wstring.h"

// 0x1B2E60 WStrCat: dst=EAX, src=ECX; a leaf (the real body).
void WStrCat(UTF16 *dst, const UTF16 *src)
{
    while (*dst != 0)
        dst++;
    *dst = *src;
    while (*src != 0)
        *++dst = *++src;
}

// 0x1B2DF0 WStrCopy (string_001.cpp): the plain copy of WStrCpy (R6e), real body.
UTF16 *WStrCopy(UTF16 *dst, const UTF16 *src)
{
    *dst = *src;
    while (*src != 0) {
        src++;
        dst++;
        *dst = *src;
    }
    return dst;
}
