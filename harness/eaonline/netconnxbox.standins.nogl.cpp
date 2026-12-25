// Stand-ins for the callees of src/eaonline/netconnxbox.cpp that live outside it (non-/GL, plain cdecl).
#include "eaonline/netconnxbox.h"

extern "C" {

volatile int g_eaSink;

unsigned int NetTick(void)                                    // 0x243210
{
    return 0x1234;
}

void *DirtyMemAlloc(int iSize) { g_eaSink = iSize; return 0; }       // 0x1B9070
void OnlineFree(void *pMem) { g_eaSink = (int)pMem; }              // 0x1FEDC0

int NetConnIdleAdd(NetConnIdleProcT *pProc, void *pData) { g_eaSink = (int)pProc + (int)pData + 34; return g_eaSink; }   // 0x215910 (netconnidle.cpp, p4x)
void NetConnIdleReset(void) { g_eaSink = 35; }                      // 0x215A10
int NetConnIdleDel(NetConnIdleProcT *pProc, void *pData) { g_eaSink = (int)pProc + (int)pData + 36; return g_eaSink; }   // 0x215960
const char *LobbyGetMachineId(void) { return (const char *)&g_eaSink; }   // 0x2157E0

int BuddyLocalIp(void) { return g_eaSink + 2; }                 // 0x221290
int SocketNtohl(int iHost) { return iHost + 3; }               // 0x214C20
int NetConnPlugStatus(void) { return g_eaSink + 4; }                 // 0x20F9AE
int __stdcall XOnlineTaskClose(int hSock) { return hSock + 5; }       // 0x31AA8B
void __stdcall XNetQosRelease(void *pMem) { g_eaSink = (int)pMem + 6; }   // 0x339323
void XOnlineCleanup(void) { g_eaSink = 7; }                             // 0x31B080
void XNetCleanup(void) { g_eaSink = 8; }                         // 0x339827
char *strstr(const char *pStr, const char *pFind) { return (char *)(pStr + (int)pFind); }   // 0x243BD0
void SocketCreate(int iMode) { g_eaSink = iMode + 10; }              // 0x2208D0
int __stdcall XNetStartup(void *pParams) { return (int)pParams + 11; }                    // 0x339722
int __stdcall WSAStartup(unsigned short wVersion, void *pData) { return (int)pData + wVersion + 13; }   // 0x339739
int __stdcall XOnlineStartup(int iParams) { return iParams + 12; }    // 0x31AF83
void SocketDestroy(void) { g_eaSink = 9; }                        // 0x221250

// ea9a: callees of the static helpers (NetConnFlagTag .. NetConnXblTag)
int __stdcall XOnlineGetServiceInfo(int hBuffer, int *pStatus) { return hBuffer + (int)pStatus + 14; }   // 0x31AAC6
unsigned char *__stdcall XOnlineGetLogonUsers(void) { return (unsigned char *)&g_eaSink + 15; }       // 0x31AABB
int __stdcall XOnlineTaskContinue(int hSock) { return hSock + 16; }                                  // 0x31AA80
int __stdcall XOnlineLogonTaskGetResults(int hSock) { return hSock + 17; }                                  // 0x31AAB0
void BuddyXboxControl(unsigned int uSelect, int iValue, void *pBuf, int iBufSize) { g_eaSink = uSelect + iValue + (int)pBuf + iBufSize + 18; }   // 0x220F90
unsigned long strtoul(const char *pText, char **ppEnd, int iBase) { return (unsigned long)pText + (unsigned long)ppEnd + iBase + 19; }   // 0x246111
unsigned int __stdcall XNetGetTitleXnAddr(void *pAddr) { return (unsigned int)pAddr + 21; }           // 0x33932E
int __stdcall XNetConnect(int iHost) { return iHost + 22; }                                         // 0x3394FB
int __stdcall XNetGetConnectStatus(int iHost) { return iHost + 23; }                                         // 0x339506
int __stdcall XOnlineGetSession(void *pAddr, void *pKid, void *pKey) { return (int)pAddr + (int)pKid + (int)pKey + 24; }   // 0x31AB0B
int __stdcall XNetRegisterKey(void *pKid, void *pKey) { return (int)pKid + (int)pKey + 25; }             // 0x3392A9
int __stdcall XNetQosListen(void *pKid, int iA, int iB, int iC, int iD) { return (int)pKid + iA + iB + iC + iD + 26; }   // 0x3392F8
int __stdcall XNetQosServiceLookup(int iA, int iB, void *ppDns) { return iA + iB + (int)ppDns + 27; }        // 0x339511
int __stdcall XOnlineLogon(void *pUsers, void *pServices, int iCount, int iEvent, int *phTask) { *phTask = iEvent + 28; return (int)pUsers + (int)pServices + iCount; }   // 0x31AAA1
int __stdcall XOnlineGetUsers(void *pUsers, int *pCount) { *pCount = (int)pUsers + 29; return g_eaSink; }   // 0x31AA96
unsigned int __stdcall XGetDevices(const void *pType) { return (unsigned int)pType + 30; }            // 0x363D8F
int __stdcall XGetDeviceChanges(const void *pType, unsigned int *pIns, unsigned int *pRem) { *pIns = 31; *pRem = (unsigned int)pType; return g_eaSink + 32; }   // 0x363DB1
int __stdcall XGetDeviceEnumerationStatus(void) { return g_eaSink + 33; }                               // 0x3656D5
extern const char g_XDeviceTypeMu[16]; const char g_XDeviceTypeMu[16] = { 1 };                                                               // 0x362CE8
int _stricmp(const char *pA, const char *pB) { return (int)pA - (int)pB + 20; }                      // 0x244C51

}
