// Front-end screen C_vt_003ABEE4 (g_screenMgr+0x2F0) and its text helpers (config/tu_split.csv tu 212,
// 0x7BDD0-0x7CD40). Only the formatting wrapper is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003ABEE4.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include <stdio.h>

// FUNCTION: 0x0007bdd0
void FormatBankText(unsigned short *out, ...)
{
    const int *args = reinterpret_cast<const int *>(&out + 1);
    FormatTextArgs(args, out, g_textBank->strings[0x3B5], args + 1);
}

// A UTF-16 argument for WStrFormat: a short inline buffer and an optional string that replaces it.
struct SNumberArg
{
    UTF16        buf[30];
    const UTF16 *text;
};

// FUNCTION: 0x0007cc90
// Formats `format` with the two integers *args and *rest (each as "%d" in UTF-16) into `out`.
void FormatTextArgs(const int *args, unsigned short *out, const unsigned short *format, const int *rest)
{
    char text[32];
    SNumberArg a, b;
    a.text = 0;
    sprintf(text, "%d", *args);
    Utf8ToUnicode(text, a.buf, 30);
    b.text = 0;
    sprintf(text, "%d", *rest);
    Utf8ToUnicode(text, b.buf, 30);
    WStrFormat(out, format, a.text ? a.text : a.buf, b.text ? b.text : b.buf, 0, 0);
}
