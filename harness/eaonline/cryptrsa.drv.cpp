// Driver for src/eaonline/cryptrsa.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/cryptrsa.h"

extern "C" void BnModMul(unsigned short *pOut, int iDigits, const unsigned short *pA, const unsigned short *pB,
                         const unsigned short *pMod);

EaArc4T g_eaArc4;
EaSha1T g_eaSha1;
EaRsaT g_eaRsa;
unsigned char g_eaRsaBuf[64];
unsigned short g_eaBn[3][64];

extern "C" __declspec(dllexport) void HarnessEntry()
{
    EaArc4Init(&g_eaArc4, g_eaRsaBuf, 16, 2);
    EaArc4Apply(&g_eaArc4, g_eaRsaBuf, 32);
    EaSha1Init(&g_eaSha1);
    EaSha1Update(&g_eaSha1, g_eaRsaBuf, 40);
    EaSha1Final(&g_eaSha1, g_eaRsaBuf, 20);
    BnModMul(g_eaBn[0], 8, g_eaBn[1], g_eaBn[2], g_eaBn[2]);
    EaRsaSetKey(&g_eaRsa, g_eaRsaBuf, 64, g_eaRsaBuf, 4);
    EaRsaPad(&g_eaRsa, g_eaRsaBuf, 16);
    EaRsaSetBlock(g_eaRsaBuf, g_eaRsaBuf + 16, 16);
    EaRsaPublic(&g_eaRsa);
}
