// Driver for src/eaonline/protossl.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/protossl.h"

EaArc4T g_eaSslState;
unsigned char g_eaSslBuf[64];
int g_eaSslLen;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    SslT *pSsl;

    EaRandomBytes(16, &g_eaSslState, g_eaSslBuf);
    pSsl = SslNew();
    SslReset(pSsl, 1);
    EaMd5Hash(g_eaSslBuf, 16, (char *)g_eaSslBuf);
    EaSha1Hash(g_eaSslBuf, 16, g_eaSslBuf);
    SslAccept(pSsl, 0, g_eaSslBuf, &g_eaSslLen);
    SslDestroy(pSsl);
}
