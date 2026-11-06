// esc186: the real body of Utf8ToUnicode 0x1B2C60 (MATCH in src/cg1/string/unicode.cpp; keep in step) for
// harnesses that had an opaque (clobber-call) stand-in: the game's 0x1B2C60 is a leaf (standinaudit --leaf).
#pragma once
#include "cg1/unicode.h"
#include "core/conv.h"

static const UTF8 kTrailingBytesForUTF8_r[256] = {
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, 3,3,3,3,3,3,3,3,4,4,4,4,5,5,5,5
};
static const unsigned long kOffsetsFromUTF8_r[6] = {
    0x00000000UL, 0x00003080UL, 0x000E2080UL, 0x03C82080UL, 0xFA082080UL, 0x82082080UL
};

// esc514: `extern inline` as in src/cg1/string/unicode.cpp (a COMDAT callee is clobber-all for its callers).
extern inline void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    while (*src != 0 && size > 1) {
        unsigned long ch = 0;
        int extraBytesToRead = kTrailingBytesForUTF8_r[(UTF8)*src];
        switch (extraBytesToRead) {
        case 3: ch += (UTF8)*src++; ch <<= 6;
        case 2: ch += (UTF8)*src++; ch <<= 6;
        case 1: ch += (UTF8)*src++; ch <<= 6;
        case 0: ch += (UTF8)*src++;
        }
        *dst++ = (UTF16)(ch - kOffsetsFromUTF8_r[extraBytesToRead]);
        size--;
    }
    *dst = 0;
#ifdef UTF8_REAL_XMM_CLOBBER
    __asm { xorps xmm0, xmm0 }
    __asm { xorps xmm1, xmm1 }
    __asm { xorps xmm2, xmm2 }
    __asm { xorps xmm3, xmm3 }
    __asm { xorps xmm4, xmm4 }
    __asm { xorps xmm5, xmm5 }
    __asm { xorps xmm6, xmm6 }
    __asm { xorps xmm7, xmm7 }
#endif
}
