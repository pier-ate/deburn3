// Driver for src/eaonline/cryptmd5.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/cryptmd5.h"

CryptMd5T g_eaMd5;
char g_eaMd5Out[40];

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CryptMd5Init(&g_eaMd5);
    CryptMd5Update(&g_eaMd5, (const unsigned char *)"abc", -1);
    CryptMd5Final(&g_eaMd5, g_eaMd5Out, 33);
}
