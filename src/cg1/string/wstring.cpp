// Wide-string helpers: copy, append, compare, numbers as text and texts with "%1".."%9" in them.
#include "core/consts/barrier.h"
#include "core/consts/moremaths.h"
#include "core/consts/unitscale.h"
#include "core/defs.h"
#include "cg1/wstring.h"

// FUNCTION: 0x001b2df0 ?WStrCopy@@YAPAGPAGPBG@Z
// Copies the text and returns the place of its terminator in dst. The same as the header's inline WStrCpy (cg1/wstring.h).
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

// FUNCTION: 0x001b2e20
// Copies what fits into `size` characters with the terminator, and returns the terminator.
UTF16 *WStrNCpy(UTF16 *dst, const UTF16 *src, int size)
{
    // size is address-taken in the original (a debug check compiled out), which keeps it on the stack.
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

// FUNCTION: 0x001b2e60
void WStrCat(UTF16 *dst, const UTF16 *src)
{
    while (*dst != 0)
        dst++;
    *dst = *src;
    while (*src != 0)
        *++dst = *++src;
}

// FUNCTION: 0x001b2ea0
// Appends src as far as it fits into the `size` characters of dst with the terminator, and returns the terminator.
UTF16 *WStrNCat(UTF16 *dst, int size, const UTF16 *src)
{
    // size is address-taken in the original (a debug check compiled out), which keeps it on the stack.
    { const void *sizeAddr = &size; (void)sizeAddr; }
    UTF16 *last = dst + size - 1;
    while (*dst != 0)
        dst++;
    *dst = *src;
    while (dst < last) {
        if (*src == 0)
            return dst;
        *++dst = *++src;
    }
    *last = 0;
    return last;
}

// FUNCTION: 0x001b2ef0 ?IntToWStr@@YAPAGPAGIHG@Z
// Decimal, at most 12 digits, a separator every three digits if one is given, zero-padded to
// minDigits. Returns the terminator.
// Must stay `extern inline` and be defined here only (its callers depend on it), and the zeros must be written with
// `minDigits > count` on dst itself.
extern inline UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    UTF16 digits[16];
    int group  = 0;
    int count  = 0;
    int length = 0;
    do {
        unsigned rest = value / 10;
        digits[length] = (UTF16)(value - rest * 10 + '0');
        if (rest == 0) {
            count++;
            length++;
            break;
        }
        if (separator != 0 && ++group == 3) {
            group = 0;
            digits[++length] = separator;
        }
        count++;
        length++;
        value = rest;
    } while (count < 12);

    while (minDigits > count) {
        *dst++ = '0';
        count++;
    }
    while (length > 0)
        *dst++ = digits[--length];
    *dst = 0;
    return dst;
}

// FUNCTION: 0x001b2f90
// Copies format text up to the next "%1".."%9" and returns the digit, or 0 at the end of the
// format. "%%" is a literal '%'; a '%' before anything else is dropped.
int CopyToNextArg(UTF16 **dst, const UTF16 **fmt)     // not static: the final link's /ORDER needs the name, LNK4037
{
    const UTF16 *s = *fmt;
    UTF16 *d = *dst;
    while (*s) {
        UTF16 c = *s++;
        UTF16 out;      // matching: set in both arms, never a copy of c that is changed later
        if (c == '%') {
            out = *s;
            if (out == '%') {
                s++;
            } else {
                if (out >= '1' && out <= '9') {
                    s++;
                    *dst = d;
                    *fmt = s;
                    return out - '0';
                }
                continue;
            }
        } else {
            out = c;
        }
#if defined(_M_IX86) && _MSC_VER < 1400
        // ONLY-MATCHING: a plain d++. The arms are equal and leave no code, but they decide the registers.
#define STEP2(a, b) ((a) > (b) ? d + 1 : d + 1)
#define STEP4(a, b) ((a) > (b) ? STEP2(b, a) : STEP2(b, a))
        *d = out;
        d = d > s ? STEP4(s, d) : STEP4(s, d);
#undef STEP4
#undef STEP2
#else
        *d++ = out;
#endif
    }
    *d = 0;
    *dst = d;
    *fmt = s;
    return 0;
}

// FUNCTION: 0x001b2ff0
// Expands "%1".."%4" in fmt with the given strings. Returns the terminator. The text ends at an argument that is missing (0, or
// "%5" to "%9"): the gotos go there from inside the switch.
UTF16 *WStrFormat(UTF16 *dst, const UTF16 *fmt, const UTF16 *arg1, const UTF16 *arg2,
                  const UTF16 *arg3, const UTF16 *arg4)
{
    for (;;) {
        switch (CopyToNextArg(&dst, &fmt)) {
        case 0:
            return dst;
        case 1:
            if (!arg1)
                goto fail;
            WStrCpy(dst, arg1);
            break;
        case 2:
            if (!arg2)
                goto fail;
            WStrCpy(dst, arg2);
            break;
        case 3:
            if (!arg3)
                goto fail;
            WStrCpy(dst, arg3);
            break;
        case 4:
            if (!arg4)
                goto fail;
            WStrCpy(dst, arg4);
            break;
        default:
            goto fail;
        }
        dst += WStrLen(dst);
    }
fail:
    *dst = 0;
    return dst;
}

// FUNCTION: 0x001b3150
// Compares character by character: -1, 0 or 1. Must stay a do-while with the condition `c <= d`, which is always true
// there, and *b must be read only after the test of c.
int WStrCmp(const UTF16 *a, const UTF16 *b)
{
    UTF16 c, d;
    do {
        c = *a;
        if (!c) {
            if (*b)
                return -1;
            return 0;
        }
        d = *b;
        if (!d)
            return 1;
        if (c < d)
            return -1;
        if (c > d)
            return 1;
        a++;
        b++;
    } while (c <= d);
    return 1;
}
