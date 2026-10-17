// esc186: the real body of IntToWStr 0x1B2EF0 (MATCH in src/cg1/string/string_001.cpp; keep in step) for
// harnesses that had an opaque (clobber-call) stand-in: the game's 0x1B2EF0 is a leaf (standinaudit --leaf).
// CHECK THE CONVENTION before using it (harness.py --dump IntToWStr): the game's is dst=EAX, value=ECX,
// minDigits/separator on the stack, but in the hud harness this copy took dst on the stack (also with
// CONV_STACK on the two stack params), which lost 0x4F630 MATCH; esc186 uses it nowhere for that reason.
#pragma once

unsigned short *IntToWStr(unsigned short *dst, unsigned value, int minDigits, unsigned short separator)
{
    unsigned short digits[16];
    int group  = 0;
    int count  = 0;
    int length = 0;
    do {
        unsigned rest = value / 10;
        digits[length] = (unsigned short)(value - rest * 10 + '0');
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
