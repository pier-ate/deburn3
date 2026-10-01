// Wide-string helpers (UTF-16), src/cg1/string/string_001.cpp. Arguments arrive in registers
// (dst=EAX, src=ECX); `size` counts characters including the terminator.
#ifndef CG1_WSTRING_H
#define CG1_WSTRING_H

#include "cg1/unicode.h"

// Out-of-line copy at 0x1B2DF0 (inlined into WStrFormat and elsewhere).
inline void WStrCpy(UTF16 *dst, const UTF16 *src)
{
    *dst = *src;
    while (*src != 0)
        *++dst = *++src;
}

inline int WStrLen(const UTF16 *s)
{
    int n = 0;
    while (s[n] != 0)
        n++;
    return n;
}

UTF16 *WStrNCpy(UTF16 *dst, const UTF16 *src, int size);              // 0x1B2E20
void   WStrCat(UTF16 *dst, const UTF16 *src);                         // 0x1B2E60
UTF16 *WStrNCat(UTF16 *dst, const UTF16 *src, int size);              // 0x1B2EA0
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator);  // 0x1B2EF0
UTF16 *WStrFormat(UTF16 *dst, const UTF16 *fmt, const UTF16 *arg1, const UTF16 *arg2,
                  const UTF16 *arg3, const UTF16 *arg4);              // 0x1B2FF0 (arg4 in EBX)

#endif
