// Stand-ins for the callees of src/eaonline/xluserxbox.cpp that live in other modules (non-/GL, plain cdecl).
#include "eaonline/xluserxbox.h"
#include "eaonline/netconnxbox.h"
#include "eaonline/tagfield.h"

extern "C" {

volatile int g_eaSinkX;

const char *TagFieldFind(const char *pRecord, const char *pName) { return pRecord + (int)pName; }          // 0x2134B0
int TagFieldSetNumber(char *pRecord, int iLength, const char *pName, int iValue) { return iLength + iValue + (int)pName + (int)pRecord; }   // 0x213630
int TagFieldSetString(char *pRecord, int iLength, const char *pName, const char *pValue) { return iLength + (int)pValue + (int)pName; }   // 0x213970
int TagFieldGetString(const char *pData, char *pBuf, int iLength, const char *pDefault) { return iLength + (int)pData + (int)pBuf + (int)pDefault; }   // 0x214040
int TagFieldGetNumber(const char *pData, int iDefval) { return (int)pData + iDefval + 1; }                  // 0x213DA0

unsigned int NetConnElapsed(void) { return 0x1234; }                                                       // 0x243210
void *DirtyMemAlloc(int iSize) { g_eaSinkX = iSize; return 0; }                                            // 0x1B9070
void DirtyMemFree(void *pMem) { g_eaSinkX = (int)pMem; }                                                   // 0x1FEDC0
int NetConnStatus(unsigned int uSelect, void *pBuf, int iBufSize) { return (int)uSelect + (int)pBuf + iBufSize + 1; }   // 0x2155A0
int NetConnQuery(const char *pAddr, void *pBuf, int iBufSize) { return (int)pAddr + (int)pBuf + iBufSize + 2; }   // 0x2152A0
int NetConnConnect(const void *pConfig, const char *pParams) { return (int)pConfig + (int)pParams + 3; }   // 0x2153B0
int NetConnIdleAdd(NetConnIdleProcT *pProc, void *pData) { return (int)pProc + (int)pData + 4; }          // 0x215910
int NetConnIdleDel(NetConnIdleProcT *pProc, void *pData) { return (int)pProc + (int)pData + 5; }          // 0x215960
int NetConnClose(void) { return g_eaSinkX + 6; }                                                           // 0x215530

}
