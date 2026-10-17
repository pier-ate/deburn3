// Wide-string helpers (UTF-16), src/cg1/string/string_001.cpp. Arguments arrive in registers
// (dst=EAX, src=ECX); `size` counts characters including the terminator.
#ifndef CG1_WSTRING_H
#define CG1_WSTRING_H

#include "cg1/unicode.h"

// Out-of-line copy at 0x1B2DF0 (inlined into WStrFormat and elsewhere). Returns the end of the
// copy (the terminator): that return is why dst arrives in EAX (esc4; 0x5A225 writes through it).
inline UTF16 *WStrCpy(UTF16 *dst, const UTF16 *src)
{
    // Two walking pointers (wave2-frontend rule 5: `*++dst = *++src` becomes a dst - src offset).
    *dst = *src;
    while (*src != 0) {
        src++;
        dst++;
        *dst = *src;
    }
    return dst;
}

// Two definitions of the copy (RULES R6e): WStrCpy above is the header inline expanded in place;
// WStrCopy is the plain function at 0x001B2DF0 (string_001.cpp; dst=EAX, src=ECX, returns the end),
// which the game calls from 11 functions: render2d_005 0x1C3750/0x1C3A80/0x1C4030, 0xAEE30,
// 0x5A010 (awards), 0x81BB0 (screens_021), 0x8A340, 0xC8CD0, 0x17A720 (score_003); 0xD19F0 and
// 0xEF600 are not decompiled yet (esc41). Every call there is out of line: use WStrCopy, not
// WStrCpy under inline_depth(0).
UTF16 *WStrCopy(UTF16 *dst, const UTF16 *src);

inline int WStrLen(const UTF16 *s)
{
    int n = 0;
    while (s[n] != 0)
        n++;
    return n;
}

// Number separators: L",", L".", L"+", L"-" at 0x3F7B00/04/08/0C (two characters each).
// UpdateNumberSeparators (0x173D0) rewrites the first two per language. Shared by the front-end
// and HUD formatters (were declared in frontend/fetext.h and hud/hudwidget.h).
extern UTF16 g_thousandSep;             // 0x003F7B00
extern UTF16 g_decimalPoint;            // 0x003F7B04
extern UTF16 g_minusSign;               // 0x003F7B0C
extern UTF16 g_plusSign;                // 0x003F7B08

int    WStrCmp(const UTF16 *a, const UTF16 *b);                       // 0x1B3150 (a=EAX, b=EDX)
UTF16 *WStrNCpy(UTF16 *dst, const UTF16 *src, int size);              // 0x1B2E20
void   WStrCat(UTF16 *dst, const UTF16 *src);                         // 0x1B2E60
UTF16 *WStrNCat(UTF16 *dst, const UTF16 *src, int size);              // 0x1B2EA0
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator);  // 0x1B2EF0
UTF16 *WStrFormat(UTF16 *dst, const UTF16 *fmt, const UTF16 *arg1, const UTF16 *arg2,
                  const UTF16 *arg3, const UTF16 *arg4);              // 0x1B2FF0 (arg4 in EBX)

// WStrFormat with one string argument, as a `static __forceinline` wrapper (RULES esc44). Use it in a caller
// whose body holds an aligned object (a CVec2/CVec4 local, or an inline helper's temporary such as
// ShowTextPanel's) where the game still passes arg4 in EBX (`xor ebx,ebx` before the call, 0x14 bytes
// popped): called directly from such a body, WStrFormat's EBX parameter moves onto the stack in the whole
// program (R11/esc43). 0xAA2F0 ShowJoinProgress (esc168), 0xC8CD0 FeTitleApplyStyle (esc170).
static __forceinline UTF16 *WStrFormat1(UTF16 *dst, const UTF16 *fmt, const UTF16 *arg)
{
    return WStrFormat(dst, fmt, arg, 0, 0, 0);
}

#endif
