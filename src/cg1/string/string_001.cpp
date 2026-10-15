// Wide-string helpers, config/tu_split.csv tu 523.
#include "core/defs.h"
#include "cg1/wstring.h"

// FUNCTION: 0x001b2df0 ?WStrCopy@@YAPAGPAGPBG@Z
// The plain copy of the header inline WStrCpy (cg1/wstring.h; R6e).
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
// Returns the terminator written, or the end of the copy.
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
UTF16 *WStrNCat(UTF16 *dst, const UTF16 *src, int size)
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

// FUNCTION: 0x001b2ef0 ?IntToWStr@@YAPAGPAGIHG@Z NONMATCHING
// p590: the harness now finds the symbol (the FUNCTION line lacked the mangled name; driver HarnessNumbers also in inline_depth(0)). Diff is the entry convention only (body identical; game dst=EAX->EBX, ours 3 stack params with value=ECX). Also tried: all callers passing a non-constant dst (g_dp+n), no stack-local caller, no ITOW callers, no out copy local, dst used directly, pad as while(pad-- > 0).
// Convention: the game passes dst in EAX (copied to EBX at entry) and value in ECX with minDigits/separator on the stack; ours
// passes dst on the stack (EAX is reused for the 0xCCCCCCCD multiplier inside the digit loop, and dst is first used late), which
// renumbers the registers. Loop order matches. p479 tried: a top-of-function copy local `out = dst` (ours then loads it from the
// stack at entry, still not EAX).
// Decimal, at most 12 digits, a separator every three digits if one is given, zero-padded to
// minDigits. Returns the terminator.
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    UTF16 digits[16];
    UTF16 *out = dst;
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

    if (minDigits > count) {
        int pad = minDigits - count;
        for (int i = 0; i < pad; i++)
            out[i] = '0';
        out += pad;
    }
    while (length > 0)
        *out++ = digits[--length];
    *out = 0;
    return out;
}

// FUNCTION: 0x001b2f90  (NONMATCHING: register choice only. The game keeps the format pointer in EAX and the character in DX; the harness uses ECX and AX. Block layout matches)
// Copies format text up to the next "%1".."%9" and returns the digit, or 0 at the end of the
// format. "%%" is a literal '%'; a '%' before anything else is dropped.
int CopyToNextArg(UTF16 **dst, const UTF16 **fmt)     // not static: the final link's /ORDER needs the name, LNK4037
{
    const UTF16 *s = *fmt;
    UTF16 c = *s;
    UTF16 *d = *dst;
    while (c != 0) {
        s++;
        if (c == '%') {
            c = *s;
            if (c == '%') {
                s++;
            } else {
                if (c >= '1' && c <= '9') {
                    s++;
                    *dst = d;
                    *fmt = s;
                    return c - '0';
                }
                goto next;
            }
        }
        *d++ = c;
    next:
        c = *s;
    }
    *d = 0;
    *dst = d;
    *fmt = s;
    return 0;
}

// FUNCTION: 0x001b2ff0
// Expands "%1".."%4" in fmt with the given strings. Returns the terminator.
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

// FUNCTION: 0x001b3150  (NONMATCHING: same compares and exits, but VC rotates the loop and preloads the next characters (and loads *b first); the game tests at the top and jumps back. Tried for/while/goto/index/tail-recursion forms)
// Code-unit comparison: -1, 0 or 1 (a=EAX, b=EDX).
int WStrCmp(const UTF16 *a, const UTF16 *b)
{
    for (;;) {
        UTF16 c = *a;
        UTF16 d = *b;
        if (c == 0)
            return -(d != 0);
        if (d == 0)
            return 1;
        if (c < d)
            return -1;
        if (c > d)
            return 1;
        a++;
        b++;
    }
}
