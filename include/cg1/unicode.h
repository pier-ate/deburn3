// UTF-8 <-> UTF-16 conversion (after Unicode, Inc.'s ConvertUTF.c), src/cg1/string/unicode.cpp.
// `size` is the room in dst with the terminator: bytes for UnicodeToUtf8, 16-bit characters for the other two. What does not fit is
// left out; only Utf8ToUnicodeChecked reports it (an EConvertResult).
#ifndef CG1_UNICODE_H
#define CG1_UNICODE_H

typedef unsigned short UTF16;
typedef unsigned char  UTF8;

enum EConvertResult
{
    CONVERT_OK              = 0,
    CONVERT_SOURCEEXHAUSTED = 1,
    CONVERT_TARGETEXHAUSTED = 2,
    CONVERT_SOURCEILLEGAL   = 3
};

// The tables of ConvertUTF.c, defined in src/cg1/input/pad.cpp.
extern const UTF8 kTrailingBytesForUTF8[256];                       // 0x003A6868
extern const unsigned long kOffsetsFromUTF8[6];                     // 0x003A6968
extern const UTF8 kFirstByteMark[7];                                // 0x003A6980

void UnicodeToUtf8(const UTF16 *src, char *dst, int size);         // 0x1B2B90 (src=EAX, dst=ECX)
// Must keep the source as the first parameter, for the callers (0x589E0).
void Utf8ToUnicode(const char *src, UTF16 *dst, int size);         // 0x1B2C60 (dst=EAX, src=EDX)
int  Utf8ToUnicodeChecked(const char *src, UTF16 *dst, int size);  // 0x1B2CE0 (dst=EAX, src=EDX)

#endif
