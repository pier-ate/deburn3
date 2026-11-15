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

// FUNCTION: 0x001b2ef0 ?IntToWStr@@YAPAGPAGIHG@Z
// p592: MATCH. The game passes dst in EAX (copied to EBX at entry), value in ECX, minDigits/separator on the stack. The
// register choice follows the pad code: `for (i < pad) out[i] = '0'; out += pad` (and every pointer-compare form) left dst on
// the stack, while the zero pad written as a count-up `while (minDigits > count) { *dst++ = '0'; count++; }` on the parameter
// itself (no `out` local) gives dst=EAX and the game's rep stosd pad. (`count < minDigits` flips the compare operands.)
// Decimal, at most 12 digits, a separator every three digits if one is given, zero-padded to
// minDigits. Returns the terminator.
// esc514: `extern inline`, defined here only (cg1/wstring.h declares it). The game's callers keep no XMM or
// scratch value across the call (0 of 29 sites, esc512) although the body uses no XMM register: a COMDAT
// (inline) callee is clobber-all for its callers (R6b). `extern` makes this module emit the copy although
// nothing here calls it, so it stays at its place in the module (a header inline's copy would go to the
// first module that calls it). build/agent_esc514/lab9a.cpp.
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

// FUNCTION: 0x001b2f90  (NONMATCHING: register choice only. The game keeps the format pointer in EAX and the character in DX, ours ECX and AX; block layout matches; tried: decl order, int return local, while-ptr/for loops, else-if, shared return label, `while(*s){c=*s++}` + separate `n` for the char after '%' [gives s=EAX/n=DX/movzx after stores but c in CX, extra push esi, dst/fmt move to EBX/EDI and costs WStrFormat]; suspect: c and the post-'%' char are one variable in a loop shape not yet found; best score 36; esc671 (36 holds): `while (*s) { c = *s++; ..continue.. }` 82, `while ((c = *s) != 0)` / for-break 69, an int digit local 36, a result variable with a shared tail 48, `unsigned int c` 42. Returning `s[-1] - '0'` after `*fmt = ++s` scores 24 (all rows register names + the memory re-read; c still takes AX, so the return value is not what gives c its register) and a 420 s permuter run only found the WRONG `return *s - '0'` after the increment (22): neither kept)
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

// FUNCTION: 0x001b3150
// esc164: the game's loop is not rotated (test at the top, `jmp` back) because it is a do-while whose
// condition `c <= d` is already known true at the bottom (the `c > d` return precedes it): c2 folds the
// bottom test into an unconditional jmp. A `for (;;)`/`while` loop is always rotated (score 22).
// *b is read after the c test (and again in the `!c` arm, as two returns): with `d = *b` loaded
// before the test LTCG swaps the two pointers' registers (a=EDX, b=EAX->ESI; score 4). The inlined
// copy in 0xBBB90 (cmp word [esi+eax],0 in the `!c` arm) shows the same order.
// Code-unit comparison: -1, 0 or 1 (a=EAX, b=EDX).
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
