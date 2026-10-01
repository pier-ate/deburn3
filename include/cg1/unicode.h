// UTF-8 <-> UTF-16 conversion (after Unicode, Inc.'s ConvertUTF.c), src/cg1/string/unicode.cpp.
// `size` is the destination capacity in characters, including the terminator.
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

void UnicodeToUtf8(const UTF16 *src, char *dst, int size);         // 0x1B2B90 (src=EAX, dst=ECX)
void Utf8ToUnicode(UTF16 *dst, const char *src, int size);         // 0x1B2C60 (dst=EAX, src=EDX)
int  Utf8ToUnicodeChecked(UTF16 *dst, const char *src, int size);  // 0x1B2CE0 (dst=EAX, src=EDX)

#endif
