// EA online SDK: the asynchronous host lookup list at 0x226500-0x226970 (config/tu_split_eaonline.csv ea22). Non-/GL C.
#ifndef EAONLINE_226500_H
#define EAONLINE_226500_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct EaXuidT { unsigned int uA; unsigned int uB; unsigned int uC; } EaXuidT;   // 12 bytes

typedef struct EaDnsResultT      // what the XDK lookup call stores in EaDnsNodeT::pXn (+0x18)
{
    unsigned char aPad8[8];
    unsigned int uFlags;         // +0x08 bit 0 = answered
    unsigned char aPad[0x0A];
    unsigned short uPort;        // +0x16
} EaDnsResultT;

typedef struct EaDnsNodeT
{
    struct EaDnsNodeT *pNext;    // +0x00
    int iFlag;                   // +0x04 result value (1 = local / default)
    int iId;                     // +0x08 id handed to the caller
    EaXuidT xuid;                // +0x0C parsed user id
    EaDnsResultT *pXn;           // +0x18 XDK lookup object
    unsigned char aResult[0x18]; // +0x1C
    unsigned char aOut34[0x24];  // +0x34
    unsigned char aOut58[8];     // +0x58
    unsigned char aOut60[0x10];  // +0x60
    int hTask;                   // +0x70 XOnline task
    int iState;                  // +0x74 0 start, 1 pending, 2 lookup running, 3 done, 4 failed
    int iType;                   // +0x78 0 = user, 1 = host name
    int iNameLen;                // +0x7C
    char aName[0x100];           // +0x80
} EaDnsNodeT;                    // 0x180 bytes

typedef struct EaDnsListT
{
    EaDnsNodeT *pFirst;          // +0x00
    int iNextId;                 // +0x04
} EaDnsListT;

typedef struct EaDnsInfoT
{
    char aText[0x18];            // +0x00 "$" + 16 hex digits
    int iFlag;                   // +0x18
    int iId;                     // +0x1C
    int iPad20;                  // +0x20
    int bHost;                   // +0x24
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
