// UTF-8 <-> UTF-16 conversion, config/tu_split.csv tu 522. The tables and the switch fall-through
// decoding follow Unicode, Inc.'s ConvertUTF.c.
#include <string.h>
#include "cg1/unicode.h"
#include "core/conv.h"

// Harness hook (esc512), empty in every real build: see src/cg1/string/string_001.cpp (Utf8ToUnicode's callers
// in the game keep no XMM value across it either).
#ifndef CG1_STR_CLOBBER
#define CG1_STR_CLOBBER()
#endif

// 0x003A6868
static const UTF8 kTrailingBytesForUTF8[256] = {
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1, 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, 3,3,3,3,3,3,3,3,4,4,4,4,5,5,5,5
};

// 0x003A6968
static const unsigned long kOffsetsFromUTF8[6] = {
    0x00000000UL, 0x00003080UL, 0x000E2080UL, 0x03C82080UL, 0xFA082080UL, 0x82082080UL
};

// 0x003A6980
static const UTF8 kFirstByteMark[7] = { 0x00, 0x00, 0xC0, 0xE0, 0xF0, 0xF8, 0xFC };

// FUNCTION: 0x001b2b90
// Stops without writing the terminator if a character doesn't fit.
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
        case 1: *--dst = (char)(c | kFirstByteMark[bytesToWrite]);
        }
        dst += bytesToWrite;
        size -= bytesToWrite;
        ch = *src;
    }
    *dst = 0;
}

// FUNCTION: 0x001b2c60 ?Utf8ToUnicode@@YAXPBDPAGH@Z
// CONV_STACK(size) puts size on the stack (dst=EAX, src=EDX as the game). esc68: index the table with
// `*src` itself, not a `first` copy: the case-3 read of *src then CSEs with the index's zero-extension
// (game: `movzx esi,cl`, index in ECX, case 3 `mov eax,esi`), and one `while (a && b)` keeps one exit tail.
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    while (*src != 0 && size > 1) {
        unsigned long ch = 0;
        int extraBytesToRead = kTrailingBytesForUTF8[(UTF8)*src];
        switch (extraBytesToRead) {
        case 3: ch += (UTF8)*src++; ch <<= 6;
        case 2: ch += (UTF8)*src++; ch <<= 6;
        case 1: ch += (UTF8)*src++; ch <<= 6;
        case 0: ch += (UTF8)*src++;
        }
        *dst++ = (UTF16)(ch - kOffsetsFromUTF8[extraBytesToRead]);
        size--;
    }
    *dst = 0;
    CG1_STR_CLOBBER();
}

// FUNCTION: 0x001b2ce0 (NONMATCHING: register allocation. The game keeps dst in EAX for the whole loop and result in a stack slot; the harness moves dst to EDI, which reshuffles the rest. Statement order, strlen and the exits match; esc405 153 -> 99: index the table with `(UTF8)*src` (esc68, as Utf8ToUnicode: case 3 reuses the index's zero-extension `mov ecx,edi`, result now in a slot like the game); left: ours homes dst in EBP (passed on the STACK) and size in EAX, the game dst in EAX, srcEnd in EBP, size in its stack slot; CONV_STACK(size) puts both on the stack (105))
int Utf8ToUnicodeChecked(const char *src, UTF16 *dst, int size)
{
    int result = CONVERT_OK;
    const char *srcEnd = src + strlen(src);
    UTF8 first = (UTF8)*src;
    while (first != 0) {
        unsigned long ch = 0;
        int extraBytesToRead = kTrailingBytesForUTF8[(UTF8)*src];
        if (src + extraBytesToRead >= srcEnd) {
            result = CONVERT_SOURCEEXHAUSTED;
            break;
        }
        switch (extraBytesToRead) {
        case 3: ch += (UTF8)*src++; ch <<= 6;
        case 2: ch += (UTF8)*src++; ch <<= 6;
        case 1: ch += (UTF8)*src++; ch <<= 6;
        case 0: ch += (UTF8)*src++;
        }
        ch -= kOffsetsFromUTF8[extraBytesToRead];
        if (size <= 1) {
            result = CONVERT_TARGETEXHAUSTED;
            break;
        }
        if (ch > 0xFFFF || (ch >= 0xD800 && ch <= 0xDFFF)) {
            result = CONVERT_SOURCEILLEGAL;
            break;
        }
        *dst++ = (UTF16)ch;
        first = (UTF8)*src;
        size--;
    }
    *dst = 0;
    return result;
}
