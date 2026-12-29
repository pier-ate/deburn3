// FormatWithText for a name in UTF-8: puts a player's name into a line of text. Used by the online Crash Party and the online
// screens. frontend/raceresults.h declares another FormatWithText, for texts that are UTF-16 already.
#ifndef GAMEMODES_MODETEXT_H
#define GAMEMODES_MODETEXT_H

#include "cg1/wstring.h"

// A pointer to a UTF-8 string, mostly a player's name (0x57C398 is the local player's, at the start of his record). The
// callers build it on the stack.
struct CUtf8Text
{
    const char *text;
};

// A short UTF-16 copy of a UTF-8 string (at most 30 characters with the terminator), or a pointer to an existing wide string. Only the
// copy is ever made here: `str` stays 0.
struct CWideText
{
    UTF16        buf[30];
    const UTF16 *str;

    CWideText(const CUtf8Text &t) : str(0) { Utf8ToUnicode(t.text, buf, 30); }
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
