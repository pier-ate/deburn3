// Driver for src/eaonline/eaonline_222e60.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps the function referenced.
#include "eaonline/cryptarc4.h"

int g_eaCmp;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_eaCmp = CryptStrCmpI("abc", "ABD");
}
