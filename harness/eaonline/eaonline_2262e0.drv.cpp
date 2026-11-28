// Driver for src/eaonline/eaonline_2262e0.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/eaonline_2262e0.h"

EaSecT g_eaSec;
EaSecretT g_eaSecret;
EaSecretHalfAT g_eaHalfA;
EaSecretHalfBT g_eaHalfB;
unsigned char g_eaData[64];

extern "C" __declspec(dllexport) void HarnessEntry()
{
    EaLookupCreate((const char *)g_eaData, 2);
    EaSecretGet(&g_eaSecret, &g_eaHalfA, &g_eaHalfB);
    EaSecInit(&g_eaSec, g_eaData);
    EaSecEncrypt(&g_eaSec, g_eaData, 8);
    EaSecCheck(&g_eaSec, g_eaData, 16);
    EaSecPayloadLen(&g_eaSec, 16);
    EaSecPacketLen(&g_eaSec, 16);
    EaSecSign(&g_eaSec, g_eaData, 16);
    EaSecDecrypt(&g_eaSec, g_eaData, 8);
}
