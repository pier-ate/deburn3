// Stand-ins for the callees of src/eaonline/netconnxbox.cpp that live outside it (non-/GL, plain cdecl).
#include "eaonline/netconnxbox.h"

extern "C" {

volatile int g_eaSink;

unsigned int NetConnElapsed(void)                                    // 0x243210
{
    return 0x1234;
}

void *DirtyMemAlloc(int iSize) { g_eaSink = iSize; return 0; }       // 0x1B9070
void DirtyMemFree(void *pMem) { g_eaSink = (int)pMem; }              // 0x1FEDC0

void NetConnIdleProcDirty(void *pData, unsigned int uTick) { g_eaSink = (int)pData + 1; }   // 0x214FC0
int NetConnAddrStatus(void) { return g_eaSink + 2; }                 // 0x221290
int NetConnHostStatus(int iHost) { return iHost + 3; }               // 0x214C20
int NetConnPlugStatus(void) { return g_eaSink + 4; }                 // 0x20F9AE
int __stdcall XNetCloseSocket(int hSock) { return hSock + 5; }       // 0x31AA8B
void __stdcall XNetFreeBuffer(void *pMem) { g_eaSink = (int)pMem + 6; }   // 0x339323
void XNetCleanup(void) { g_eaSink = 7; }                             // 0x31B080
void XNetSockCleanup(void) { g_eaSink = 8; }                         // 0x339827
char *strstr(const char *pStr, const char *pFind) { return (char *)(pStr + (int)pFind); }   // 0x243BD0
void DirtyNetInit(int iMode) { g_eaSink = iMode + 10; }              // 0x2208D0
int __stdcall XNetStartup(void *pParams) { return (int)pParams + 11; }                    // 0x339722
int __stdcall WSAStartup(unsigned short wVersion, void *pData) { return (int)pData + wVersion + 13; }   // 0x339739
int __stdcall XNetStartupEx(int iParams) { return iParams + 12; }    // 0x31AF83
void DirtyNetShutdown(void) { g_eaSink = 9; }                        // 0x221250

}
