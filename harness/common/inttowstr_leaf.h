// 0x1B2EF0 IntToWStr as a harness stand-in with the original's convention: dst=EAX, value=ECX,
// minDigits/separator on the stack (caller-pop); a leaf that writes only through dst.
// Include once per TU, in a harness file that has UTF16, CONV_STACK and the declaration (cg1/wstring.h) in scope.
//
// The real body (src/cg1/string/string_001.cpp, MATCH) is the best stand-in when no caller in the build is
// aligned-mode (esc126: 0xB23F0 MATCH). With one aligned-mode caller (an `and esp,-16` frame calling it) LTCG
// re-homes dst to the stack (`push ebx; mov ebx,[esp+0x28]`, three stack slots), even with an unaligned caller
// beside it (build/agent_esc127/exp2.cpp EXP=0..3); the game keeps EAX with aligned callers (0x1A1E0, 0xE68F0,
// 0xB6F90 call it at an aligned site). Open (R7d). For those TUs, INTTOWSTR_REAL_BODY stays undefined and the
// stand-in below keeps dst out of a callee-saved register (no loop) and pins value to ECX as a shift count.
#pragma once

#ifdef INTTOWSTR_REAL_BODY
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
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
#else
UTF16 *IntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    CONV_STACK(minDigits);
    CONV_STACK(separator);
    dst[0] = (UTF16)((unsigned)(minDigits + separator) >> value);
    dst[1] = 0;
    return dst + 1;
}
#endif
