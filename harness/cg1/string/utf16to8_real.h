// esc186: the real body of UnicodeToUtf8 0x1B2B90 (MATCH in src/cg1/string/unicode.cpp; keep in step) for
// harnesses that had an opaque (clobber-call) stand-in: the game's 0x1B2B90 is a leaf (standinaudit --leaf).
#pragma once
#include "cg1/unicode.h"

static const UTF8 kFirstByteMark_r[7] = { 0x00, 0x00, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC };

void UnicodeToUtf8(const UTF16 *src, char *dst, int size)
{
    UTF16 ch = *src;
    while (ch != 0 && size > 1) {
        unsigned long c = ch;
        src++;
        UTF8 bytesToWrite = 0;
        if (c < 0x80)
            bytesToWrite = 1;
        else if (c < 0x800)
            bytesToWrite = 2;
        else if (c < 0x10000)
            bytesToWrite = 3;
        else if (c < 0x200000)
            bytesToWrite = 4;
        if (bytesToWrite >= size)
            return;
        dst += bytesToWrite;
        switch (bytesToWrite) {
        case 4: *--dst = (char)((c & 0x3F) | 0x80); c >>= 6;
        case 3: *--dst = (char)((c & 0x3F) | 0x80); c >>= 6;
        case 2: *--dst = (char)((c & 0x3F) | 0x80); c >>= 6;
        case 1: *--dst = (char)(c | kFirstByteMark_r[bytesToWrite]);
        }
        dst += bytesToWrite;
        size -= bytesToWrite;
        ch = *src;
    }
    *dst = 0;
}
