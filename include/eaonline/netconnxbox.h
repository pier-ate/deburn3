// EA online SDK (DirtySock family): NetConn, the Xbox network connection module: netconnxbox.cpp (0x214CD0-0x2157E0)
// and netconnidle.cpp (0x2157E0-0x215A30: machine id, NetConnIdle*). The game declares some of it in include/cg1/netconn.h.
#ifndef EAONLINE_NETCONNXBOX_H
#define EAONLINE_NETCONNXBOX_H

#ifdef __cplusplus
extern "C" {
#endif

// periodic callback registered with NetConnIdleAdd: pData is the registered pointer, uTick the NetTick() time
typedef void (NetConnIdleProcT)(void *pData, unsigned int uTick);

// which account NetConnConnect signs in: its gamertag and its pass code
typedef struct NetConnConfigT
{
    char aUnk00[8];
    char aName[0x3C];           // +0x08
    unsigned int uPin;          // +0x44
} NetConnConfigT;

int  NetConnStartup(const char *pParams);                                // 0x2151D0
int  NetConnQuery(const char *pAddr, void *pBuf, int iBufSize);            // 0x2152A0 (iBufSize = the number of records)
int  NetConnConnect(const void *pConfig, const char *pParams);             // 0x2153B0
int  NetConnStatus(unsigned int uSelect, void *pBuf, int iBufSize);        // 0x2155A0
int  NetConnIdleAdd(NetConnIdleProcT *pProc, void *pData);                 // 0x215910 (-2 table full, -1 duplicate)
int  NetConnIdleDel(NetConnIdleProcT *pProc, void *pData);                 // 0x215960 (-1 not registered)
void NetConnIdle(void);                                                    // 0x2159B0 (runs every registered callback)
void NetConnIdleReset(void);                                               // 0x215A10 (drops every callback)
int  NetConnShutdown(unsigned int uFlags);                                 // 0x215790 (bit 1 keeps the network up)
int  NetConnClose(void);                                                   // 0x215530 (signs out of Xbox Live)
void NetConnIdleProcDirty(void *pData, unsigned int uTick);                // 0x214FC0 (the idle callback of NetConn itself)

// functions of other modules that this one calls
int  BuddyLocalIp(void);                                              // 0x221290
int  SocketNtohl(int iHost);                                         // 0x214C20
int  NetConnPlugStatus(void);                                              // 0x20F9AE (bit 0 = the cable is in)
int  __stdcall XOnlineTaskClose(int hSock);                                 // 0x31AA8B (XDK, callee pops)
void __stdcall XNetQosRelease(void *pMem);                                 // 0x339323 (XDK, callee pops)
void SocketCreate(int iMode);                                              // 0x2208D0
// NetConnXnetStart 0x214CD0 is `static` in src/eaonline/netconnxbox.cpp and must stay so (flag in ECX)
int  __stdcall XNetStartup(void *pParams);                                 // 0x339722 (XDK, XNetStartupParams)
int  __stdcall WSAStartup(unsigned short wVersion, void *pData);           // 0x339739 (XDK, WSADATA)
int  __stdcall XOnlineStartup(int iParams);                                 // 0x31AF83
void __stdcall XOnlineCleanup(void);                                         // 0x31B080 (XDK, WINAPI)
void __stdcall XNetCleanup(void);                                      // 0x339827 (XDK, WSAAPI)
void SocketDestroy(void);                                               // 0x221250

// not part of this module
unsigned int NetTick(void);                                         // 0x243210 (millisecond tick)
void *DirtyMemAlloc(int iSize);                                            // 0x1B9070 (game allocator)
void  OnlineFree(void *pMem);                                            // 0x1FEDC0

#ifdef __cplusplus
}
#endif

#endif
