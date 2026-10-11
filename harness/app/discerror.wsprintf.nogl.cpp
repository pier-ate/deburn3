// Non-LTCG stand-in for _wsprintfW (0x1CF979, XAPI, cdecl) used by ShowDiscError (src/app/discerror.cpp).
#include <stddef.h>
static void (*volatile g_wsClob)();
static const void *volatile g_wsPtr;

extern "C" int __cdecl wsprintfW(wchar_t *buffer, const wchar_t *format, ...)
{
    g_wsPtr = buffer;
    g_wsPtr = format;
    buffer[0] = 0;
    g_wsClob();
    return 0;
}
