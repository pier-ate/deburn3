// Stand-ins for src/frontend/online/C_vt_003ABE54.cpp's string callees (p232_fe; 0x989F0).
// UnicodeToUtf8 (0x1B2B90, src=EAX, dst=ECX): the real body gives the real convention.
#include "../../../src/cg1/string/unicode.cpp"

#include "cg1/wstring.h"
// 0x1B2E20 WStrNCpy (dst=EAX, src=ECX, size on the stack, caller-pop): the real body (src/cg1/string/string_001.cpp).
UTF16 *WStrNCpy(UTF16 *dst, const UTF16 *src, int size)
{
    { const void *sizeAddr = &size; (void)sizeAddr; }
    UTF16 *last = dst + size - 1;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return dst;
        *++dst = *++src;
    }
    *last = 0;
    return last;
}
