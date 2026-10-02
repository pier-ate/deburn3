// Text helpers used by the game-mode messages (placeholder names).
#ifndef GAMEMODES_MODETEXT_H
#define GAMEMODES_MODETEXT_H

#include "cg1/wstring.h"

// A UTF-8 string handed around by reference (callers build it on the stack around a literal,
// e.g. 0x57C398).
struct CUtf8Text
{
    const char *text;
};

// A short UTF-16 copy of a UTF-8 string, or a pointer to an existing wide string.
struct CWideText
{
    UTF16        buf[30];
    const UTF16 *str;

    CWideText(const CUtf8Text &t) : str(0) { Utf8ToUnicode(buf, t.text, 30); }
    const UTF16 *Get() const
    {
        if (str)
            return str;
        return buf;
    }
};

// 0x0002C080 (name=ECX, dst and fmt on the stack, cdecl): dst = fmt with %1 = name.
void FormatWithText(const CUtf8Text &name, UTF16 *dst, const UTF16 *fmt);

#endif
