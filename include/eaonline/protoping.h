// EA online SDK: the list of running pings at 0x226500-0x226970 (see protoping.cpp).
#ifndef EAONLINE_PROTOPING_H
#define EAONLINE_PROTOPING_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct EaXuidT { unsigned int uA; unsigned int uB; unsigned int uC; } EaXuidT;   // 12 bytes

typedef struct ProtoPingQosT      // the start of the XDK's XNQOS, which XNetQosLookup makes
{
    unsigned char aPad8[8];
    unsigned int uFlags;         // +0x08 axnqosinfo[0].bFlags: bit 0 = finished
    unsigned char aPad[0x0A];
    unsigned short uRttMed;      // +0x16 wRttMedInMsecs, the median round trip time in ms
} ProtoPingQosT;

// ProtoPingNodeT::iState
enum
{
    PINGSTATE_NEW = 0,
    PINGSTATE_SESSION = 1,          // waits for the user's session from Xbox Live
    PINGSTATE_PROBE = 2,            // waits for the QoS probe
    PINGSTATE_DONE = 3,
    PINGSTATE_FAILED = 4
};

// ProtoPingNodeT::iType, what is pinged
enum
{
    PINGTYPE_USER = 0,              // another player's Xbox
    PINGTYPE_SERVER = 1             // EA's server
};

typedef struct ProtoPingNodeT
{
    struct ProtoPingNodeT *pNext;    // +0x00
    int iPing;                   // +0x04 the result: the ping in ms, 0 = no answer
    int iId;                     // +0x08 id handed to the caller
    EaXuidT xuid;                // +0x0C the user to ping
    ProtoPingQosT *pQos;           // +0x18 the running probe
    unsigned char aResult[0x18]; // +0x1C to +0x70: the user's session (XONLINE_PEER_SESSION_RESULTS): xuid, title
    unsigned char aXnAddr[0x24];  // +0x34 address (XNADDR)
    unsigned char aXnKid[8];     // +0x58 session id (XNKID)
    unsigned char aXnKey[0x10];  // +0x60 session key (XNKEY)
    int hTask;                   // +0x70 XOnline task that asks for the session
    int iState;                  // +0x74 PINGSTATE_..
    int iType;                   // +0x78 PINGTYPE_..
    int iUserDataLen;                // +0x7C
    char aUserData[0x100];           // +0x80 the caller's data (iUserDataLen bytes), given back with the result
} ProtoPingNodeT;                    // 0x180 bytes

typedef struct ProtoPingRefT
{
    ProtoPingNodeT *pFirst;          // +0x00
    int iNextId;                 // +0x04
} ProtoPingRefT;

typedef struct ProtoPingResponseT
{
    char aText[0x18];            // +0x00 the user: "$" + 16 hex digits
    int iPing;                   // +0x18 the ping in ms, 0 = no answer
    int iId;                     // +0x1C
    int iPad20;                  // +0x20
    int bServer;                   // +0x24 1 = the ping of EA's server
} ProtoPingResponseT;                    // 0x28 bytes

ProtoPingRefT *ProtoPingCreate(void);                                                                      // 0x2267E0
void ProtoPingDestroy(ProtoPingRefT *pList);                                                               // 0x226800
int  ProtoPingRequest(ProtoPingRefT *pList, const unsigned char *pHex, const char *pUserData, int iUserDataLen);   // 0x226860
int  ProtoPingRequestServer(ProtoPingRefT *pList, int iUnused, const char *pUserData, int iUserDataLen);          // 0x2268A0
int  ProtoPingResponse(ProtoPingRefT *pList, void *pBuf, int *pLen, ProtoPingResponseT *pInfo);                   // 0x2268C0

#ifdef __cplusplus
}
#endif

#endif
