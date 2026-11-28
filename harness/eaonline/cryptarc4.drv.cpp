// Driver for src/eaonline/cryptarc4.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/cryptarc4.h"

CryptArc4T g_eaArc4;
unsigned char g_eaArc4Buf[64];
char g_eaArc4Text[64];

extern "C" void EaSortCtx(void *pCtx, void *pBase, int iCount, int iSize, int (*pCmp)(void *, void *, void *));   // 0x222AE0
static int EaSortCmp(void *pCtx, void *pA, void *pB) { return *(int *)pA - *(int *)pB + (int)(long)pCtx; }

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CryptArc4Init(&g_eaArc4, g_eaArc4Buf, 16, 2);
    CryptArc4Apply(&g_eaArc4, g_eaArc4Buf, 32);
    CryptArc4Text(g_eaArc4Text, 40, "seed", g_eaArc4Buf, -1, 1);
    CryptStrCmpI("abc", "ABD");
    EaSortCtx(g_eaArc4Text, g_eaArc4Buf, 16, 4, EaSortCmp);
}
