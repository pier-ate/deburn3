// Stand-ins for the callees of src/eaonline/protohttp.cpp (non-/GL, opaque calls; distinct bodies so the linker
// does not fold them).
#include "eaonline/protohttp.h"

int g_eaSink;

extern "C" {

void *SslNew(void) { g_eaSink += 1; return &g_eaSink; }   // 0x224160
void SslDestroy(void *pSsl) { g_eaSink += (int)(long)pSsl + 2; }
void *DirtyMemAlloc(int iSize) { g_eaSink += iSize + 3; return &g_eaSink; }
void OnlineFree(void *pMem) { g_eaSink += (int)(long)pMem + 4; }
void SslUpdate(void *pSsl) { g_eaSink += (int)(long)pSsl + 5; }   // 0x224400
int SslControl(void *pSsl, int iSelect, int iValue, void *pValue) { g_eaSink += (int)(long)pSsl + iSelect + iValue + (int)(long)pValue + 6; return g_eaSink; }   // 0x224C50
int SslSend(void *pSsl, const char *pData, int iLen) { g_eaSink += (int)(long)pSsl + (int)(long)pData + iLen + 7; return g_eaSink; }   // 0x224AC0
int SslRecv(void *pSsl, char *pBuf, int iLen) { g_eaSink += (int)(long)pSsl + (int)(long)pBuf + iLen + 8; return g_eaSink; }   // 0x224B40
char *strstr(const char *pStr, const char *pSub) { g_eaSink += (int)(long)pStr + (int)(long)pSub + 10; return (char *)pStr; }   // 0x243BD0
int SslConnect(void *pSsl, int iSecure, const char *pHost, unsigned int uAddr, int iPort) { g_eaSink += (int)(long)pSsl + iSecure + (int)(long)pHost + uAddr + iPort + 11; return g_eaSink; }   // 0x224240
int sprintf(char *pBuf, const char *pFormat, ...) { g_eaSink += (int)(long)pBuf + (int)(long)pFormat + 12; return g_eaSink; }   // 0x243215
int SslDisconnect(void *pSsl) { g_eaSink += (int)(long)pSsl + 9; return g_eaSink; }   // 0x2243E0

}
