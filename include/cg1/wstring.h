// Wide-string helpers (UTF-16), src/cg1/string/wstring.cpp. Where a line says nothing else, dst arrives in EAX, src or value in ECX
// and the rest on the stack; `size` counts characters including the terminator.
#ifndef CG1_WSTRING_H
#define CG1_WSTRING_H

#include "cg1/unicode.h"

// Copies a string; expanded in WStrFormat and elsewhere. Returns the end of the
// copy (the terminator), which must stay (0x5A225 writes through it).
inline UTF16 *WStrCpy(UTF16 *dst, const UTF16 *src)
{
    // Must keep two separate pointer steps.
    *dst = *src;
    while (*src != 0) {
        src++;
        dst++;
        *dst = *src;
    }
    return dst;
}

// The same as a function that is called, 0x001B2DF0 (wstring.cpp; dst=EAX, src=ECX, returns the end). Must be used
// instead of WStrCpy where the game calls it: 0x1C3750, 0x1C3A80, 0x1C4030, 0xAEE30, 0x5A010, 0x81BB0, 0x8A340, 0xC8CD0,
// 0x17A720, 0xD19F0 and 0xEF600.
UTF16 *WStrCopy(UTF16 *dst, const UTF16 *src);

inline int WStrLen(const UTF16 *s)
{
    int n = 0;
    while (s[n] != 0)
        n++;
    return n;
}

// Number separators: L",", L".", L"+", L"-" at 0x3F7B00/04/08/0C (two characters each).
// UpdateNumberSeparators (0x173D0) rewrites the first two per language.
extern UTF16 g_thousandSep;             // 0x003F7B00
extern UTF16 g_decimalPoint;            // 0x003F7B04
extern UTF16 g_minusSign;               // 0x003F7B0C
extern UTF16 g_plusSign;                // 0x003F7B08

int    WStrCmp(const UTF16 *a, const UTF16 *b);                       // 0x1B3150 (a=EAX, b=EDX)
UTF16 *WStrNCpy(UTF16 *dst, const UTF16 *src, int size);              // 0x1B2E20
void   WStrCat(UTF16 *dst, const UTF16 *src);                         // 0x1B2E60
UTF16 *WStrNCat(UTF16 *dst, int size, const UTF16 *src);              // 0x1B2EA0
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator);  // 0x1B2EF0
UTF16 *WStrFormat(UTF16 *dst, const UTF16 *fmt, const UTF16 *arg1, const UTF16 *arg2,
                  const UTF16 *arg3, const UTF16 *arg4);              // 0x1B2FF0 (arg4 in EBX, the others on the stack)

// WStrFormat with one string argument. Must be used instead of a direct call by functions that hold a CVec2 or CVec4
// (0xAA2F0 ShowJoinProgress, 0xC8CD0 FeTitleShowWinner): a direct call there changes the registers of WStrFormat for the
// whole program.
static __forceinline UTF16 *WStrFormat1(UTF16 *dst, const UTF16 *fmt, const UTF16 *arg)
{
    return WStrFormat(dst, fmt, arg, 0, 0, 0);
}

#endif
