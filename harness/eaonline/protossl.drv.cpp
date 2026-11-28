// Driver for src/eaonline/protossl.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/protossl.h"

EaArc4T g_eaSslState;
unsigned char g_eaSslBuf[64];
int g_eaSslLen;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    SslT *pSsl;

    EaRandomBytes(g_eaSslBuf, 16, &g_eaSslState);
    pSsl = SslNew();
    SslReset(pSsl, 1);
    EaMd5Hash(g_eaSslBuf, 16, (char *)g_eaSslBuf);
    EaSha1Hash(g_eaSslBuf, 16, g_eaSslBuf);
    SslAccept(pSsl, 0, g_eaSslBuf, &g_eaSslLen);
    SslConnect(pSsl, g_eaSslLen, (const char *)g_eaSslBuf, g_eaSslLen, g_eaSslLen + 1);
    SslConnect(pSsl, 1, 0, 0, 0);
    g_eaSslLen = SslOidFind(g_eaSslBuf, g_eaSslLen);
    SslUpdate(pSsl);
    g_eaSslLen += SslSend(pSsl, (const char *)g_eaSslBuf, -1);
    g_eaSslLen += SslRecv(pSsl, (char *)g_eaSslBuf, 64);
    g_eaSslLen += SslControl(pSsl, 0x73746174, 0, 0);
    SslDisconnect(pSsl);
    SslDestroy(pSsl);
}
