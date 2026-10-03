// Harness driver for src/frontend/screens/C_vt_003AC044.cpp.
#include "cg1/wstring.h"

void FormatOneString(const UTF16 *const *arg, const UTF16 *fmt, UTF16 *dst);

extern "C" __declspec(dllexport) void HarnessEntry(const UTF16 *const *arg, const UTF16 *fmt, UTF16 *dst)
{
    FormatOneString(arg, fmt, dst);
}
