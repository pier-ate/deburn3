// EA online SDK: the list of running pings at 0x226500-0x226970 (see hostlookup.cpp).
#ifndef EAONLINE_HOSTLOOKUP_H
#define EAONLINE_HOSTLOOKUP_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct EaXuidT { unsigned int uA; unsigned int uB; unsigned int uC; } EaXuidT;   // 12 bytes

typedef struct EaDnsResultT      // the start of the XDK's XNQOS, which XNetQosLookup makes
{
    unsigned char aPad8[8];
    unsigned int uFlags;         // +0x08 axnqosinfo[0].bFlags: bit 0 = finished
    unsigned char aPad[0x0A];
    unsigned short uPort;        // +0x16 no port: wRttMedInMsecs, the median round trip time in ms
} EaDnsResultT;

typedef struct EaDnsNodeT
{
    struct EaDnsNodeT *pNext;    // +0x00
    int iFlag;                   // +0x04 the result: the ping in ms, 0 = no answer
    int iId;                     // +0x08 id handed to the caller
    EaXuidT xuid;                // +0x0C the user to ping
    EaDnsResultT *pXn;           // +0x18 the running probe
    unsigned char aResult[0x18]; // +0x1C to +0x70: the user's session (XONLINE_PEER_SESSION_RESULTS): xuid, title
    unsigned char aOut34[0x24];  // +0x34 address (XNADDR)
    unsigned char aOut58[8];     // +0x58 session id (XNKID)
    unsigned char aOut60[0x10];  // +0x60 session key (XNKEY)
    int hTask;                   // +0x70 XOnline task that asks for the session
    int iState;                  // +0x74 0 new, 1 waits for the session, 2 waits for the probe, 3 done, 4 failed
    int iType;                   // +0x78 0 = user, 1 = EA's server
    int iNameLen;                // +0x7C
    char aName[0x100];           // +0x80 the caller's data (iNameLen bytes), given back with the result
} EaDnsNodeT;                    // 0x180 bytes

typedef struct EaDnsListT
{
    EaDnsNodeT *pFirst;          // +0x00
    int iNextId;                 // +0x04
} EaDnsListT;

typedef struct EaDnsInfoT
{
    char aText[0x18];            // +0x00 the user: "$" + 16 hex digits
    int iFlag;                   // +0x18 the ping in ms, 0 = no answer
    int iId;                     // +0x1C
    int iPad20;                  // +0x20
    int bHost;                   // +0x24 1 = the ping of EA's server
} EaDnsInfoT;                    // 0x28 bytes

EaDnsListT *EaDnsCreate(void);                                                                      // 0x2267E0
void EaDnsDestroy(EaDnsListT *pList);                                                               // 0x226800
int  EaDnsAddUser(EaDnsListT *pList, const unsigned char *pHex, const char *pName, int iNameLen);   // 0x226860
int  EaDnsAddHost(EaDnsListT *pList, int iUnused, const char *pName, int iNameLen);                 // 0x2268A0
int  EaDnsGetResult(EaDnsListT *pList, void *pBuf, int *pLen, EaDnsInfoT *pInfo);                   // 0x2268C0

#ifdef __cplusplus
}
#endif

#endif
