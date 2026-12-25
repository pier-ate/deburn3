// 0x1B2DF0 WStrCopy (string_001.cpp): the plain copy of WStrCpy (R6e), real body.
#define OWN_g_textBank            // (b6x) config/inobject_keep.txt
#include "cg1/wstring.h"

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
