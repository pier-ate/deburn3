// PC port: the Xbox runtime's wsprintfW (XAPI exports it like user32 on Windows: a 1024-character limit, MS wide
// format semantics, %s = a wide string). Defined without windows.h, whose declaration is a user32 import.
#include <stdarg.h>
#include <stdio.h>

extern "C" int __cdecl wsprintfW(wchar_t *out, const wchar_t *format, ...)
{
    va_list ap;
    va_start(ap, format);
    int n = _vsnwprintf(out, 1024, format, ap);
    va_end(ap);
    if (n < 0) {
        out[1023] = 0;
        n = 1023;
    }
    return n;
}
