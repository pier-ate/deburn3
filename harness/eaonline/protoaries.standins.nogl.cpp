// Stand-ins for the callees of src/eaonline/protoaries.cpp (non-/GL, opaque calls; distinct bodies).
#include "eaonline/protoaries.h"

int g_eaSink;

extern "C" {

void *malloc(unsigned int uSize) { g_eaSink += uSize + 11; return &g_eaSink; }
void free(void *pMem) { g_eaSink += (int)(long)pMem + 12; }
char *strncpy(char *pDst, const char *pSrc, unsigned int uLen) { g_eaSink += (int)(long)pDst + (int)(long)pSrc + uLen + 13; return pDst; }
int EaFn1D2238(void) { g_eaSink += 1; return g_eaSink; }
int EaFn2262F0(void *pCert, void *pKey, void *pTicket) { g_eaSink += (int)(long)pCert + (int)(long)pKey + (int)(long)pTicket + 2; return g_eaSink; }
void EaFn226330(void *pCrypt, void *pKey) { g_eaSink += (int)(long)pCrypt + (int)(long)pKey + 3; }
int EaFn226460(void *pCrypt, int iSize) { g_eaSink += (int)(long)pCrypt + iSize + 4; return g_eaSink; }
void EaFn226480(void *pCrypt, unsigned char *pPacket, int iSize) { g_eaSink += (int)(long)pCrypt + (int)(long)pPacket + iSize + 5; }
void EaFn2264E0(void *pCrypt, unsigned char *pPacket, int iSize) { g_eaSink += (int)(long)pCrypt + (int)(long)pPacket + iSize + 6; }
unsigned short __stdcall XdkNtohs(unsigned short uPort) { g_eaSink += uPort + 7; return (unsigned short)g_eaSink; }
unsigned int __stdcall XdkNtohl(unsigned int uAddr) { g_eaSink += uAddr + 8; return g_eaSink; }
void ProtoSslDestroy(void *pSsl) { g_eaSink += (int)(long)pSsl + 9; }
int ProtoAriesUpdate(ProtoAriesT *pAries) { g_eaSink += (int)(long)pAries + 10; return g_eaSink; }

}
