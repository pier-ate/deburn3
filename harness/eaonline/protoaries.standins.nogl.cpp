// Stand-ins for the callees of src/eaonline/protoaries.cpp (non-/GL, opaque calls; distinct bodies).
#include "eaonline/protoaries.h"

int g_eaSink;

extern "C" {

void *malloc(unsigned int uSize) { g_eaSink += uSize + 11; return &g_eaSink; }
void free(void *pMem) { g_eaSink += (int)(long)pMem + 12; }
char *strncpy(char *pDst, const char *pSrc, unsigned int uLen) { g_eaSink += (int)(long)pDst + (int)(long)pSrc + uLen + 13; return pDst; }
int EaFn1D2238(void) { g_eaSink += 1; return g_eaSink; }
int EaSecretGet(void *pCert, void *pKey, void *pTicket) { g_eaSink += (int)(long)pCert + (int)(long)pKey + (int)(long)pTicket + 2; return g_eaSink; }
void EaSecInit(void *pCrypt, void *pKey) { g_eaSink += (int)(long)pCrypt + (int)(long)pKey + 3; }
int EaSecPacketLen(void *pCrypt, int iSize) { g_eaSink += (int)(long)pCrypt + iSize + 4; return g_eaSink; }
void EaSecSign(void *pCrypt, unsigned char *pPacket, int iSize) { g_eaSink += (int)(long)pCrypt + (int)(long)pPacket + iSize + 5; }
void EaSecDecrypt(void *pCrypt, unsigned char *pPacket, int iSize) { g_eaSink += (int)(long)pCrypt + (int)(long)pPacket + iSize + 6; }
unsigned short __stdcall XdkNtohs(unsigned short uPort) { g_eaSink += uPort + 7; return (unsigned short)g_eaSink; }
unsigned int __stdcall XdkNtohl(unsigned int uAddr) { g_eaSink += uAddr + 8; return g_eaSink; }
void ProtoSslDestroy(void *pSsl) { g_eaSink += (int)(long)pSsl + 9; }
// ProtoAriesUpdate 0x221630 is written in src/eaonline/protoaries.cpp (ea16a)
void *ProtoSslCreate(void) { g_eaSink += 14; return &g_eaSink; }   // 0x224160
void *SslAccept(void *pListen, int iFlags, void *pAddr, int *pAddrLen) { g_eaSink += (int)(long)pListen + iFlags + (int)(long)pAddr + (int)(long)pAddrLen + 15; return &g_eaSink; }   // 0x2241B0
int SslConnect(void *pSsl, int iSecure, const char *pHost, unsigned int uAddr, int iPort) { g_eaSink += (int)(long)pSsl + iSecure + (int)(long)pHost + uAddr + iPort + 16; return g_eaSink; }   // 0x224240
void SslUpdate(void *pSsl) { g_eaSink += (int)(long)pSsl + 17; }   // 0x224400
int SslControl(void *pSsl, int iSelect, int iValue, void *pValue) { g_eaSink += (int)(long)pSsl + iSelect + iValue + (int)(long)pValue + 18; return g_eaSink; }   // 0x224C50
int SslSend(void *pSsl, const char *pData, int iLen) { g_eaSink += (int)(long)pSsl + (int)(long)pData + iLen + 19; return g_eaSink; }   // 0x224AC0
int SslRecv(void *pSsl, char *pBuf, int iLen) { g_eaSink += (int)(long)pSsl + (int)(long)pBuf + iLen + 20; return g_eaSink; }   // 0x224B40
void EaSecEncrypt(void *pCrypt, unsigned char *pData, int iLen) { g_eaSink += (int)(long)pCrypt + (int)(long)pData + iLen + 21; }   // 0x226380
int EaSecCheck(void *pCrypt, unsigned char *pData, int iLen) { g_eaSink += (int)(long)pCrypt + (int)(long)pData + iLen + 22; return g_eaSink; }   // 0x2263B0
int EaSecFn226430(void *pCrypt, int iSize) { g_eaSink += (int)(long)pCrypt + iSize + 23; return g_eaSink; }   // 0x226430

}
