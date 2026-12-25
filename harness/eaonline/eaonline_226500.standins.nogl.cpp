// Stand-ins for the callees of src/eaonline/eaonline_226500.cpp (non-/GL, opaque calls with distinct bodies).
#include "eaonline/eaonline_226500.h"

int g_eaSink226500;

extern "C" {

void *DirtyMemAlloc(int iSize) { g_eaSink226500 += iSize + 1; return &g_eaSink226500; }                              // 0x1B9070
void OnlineFree(void *pMem) { g_eaSink226500 += (int)(long)pMem + 2; }                                              // 0x1FEDC0
unsigned int SocketNtohl(unsigned int uValue) { g_eaSink226500 += (int)uValue + 3; return g_eaSink226500; }               // 0x214C20
int NetConnStatus(unsigned int uSelect, void *pBuf, int iBufSize) { g_eaSink226500 += (int)uSelect + (int)(long)pBuf + iBufSize + 4; return g_eaSink226500; }   // 0x2155A0
int BuddyHexParse(__int64 *pValue, unsigned int uLength, const unsigned char *pText) { g_eaSink226500 += (int)(long)pValue + (int)uLength + (int)(long)pText + 5; return g_eaSink226500; }   // 0x2206A0
int BuddyHexFormat(char *pDst, const unsigned __int64 *pValue) { g_eaSink226500 += (int)(long)pDst + (int)(long)pValue + 6; return g_eaSink226500; }                                         // 0x220700
int __stdcall XNetQosRelease(void *pXn) { g_eaSink226500 += (int)(long)pXn + 7; return g_eaSink226500; }             // 0x339323
int __stdcall XNetQosLookup(int iA, void *iB, void *iC, void *iD, int iE, void *pF, void *pG, int iH, int iI, int iJ, int iK, EaDnsResultT **ppResult)   // 0x339307
{
    g_eaSink226500 += iA + (int)(long)iB + (int)(long)iC + (int)(long)iD + iE + (int)(long)pF + (int)(long)pG + iH + iI + iJ + iK + (int)(long)ppResult + 8;
    return g_eaSink226500;
}
int __stdcall XOnlineGetUserSession(int iA, EaXuidT xuid, int iB, int *pTask, void *ppResult)                             // 0x31AB16
{
    g_eaSink226500 += iA + (int)xuid.uA + iB + (int)(long)pTask + (int)(long)ppResult + 9;
    return g_eaSink226500;
}
int __stdcall XOnlineTaskContinue(int hTask) { g_eaSink226500 += hTask + 10; return g_eaSink226500; }                // 0x31AA80
int __stdcall XOnlineTaskClose(int hTask) { g_eaSink226500 += hTask + 11; return g_eaSink226500; }                   // 0x31AA8B

}
