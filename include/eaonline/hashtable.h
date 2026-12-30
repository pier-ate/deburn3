// EA online SDK: the SDK's hash table (string and int keys) and the shared cache of ping times (0x221E80-0x222820).
#ifndef EAONLINE_HASHTABLE_H
#define EAONLINE_HASHTABLE_H

#ifdef __cplusplus
extern "C" {
#endif

// chained node, 12 bytes, carved out of the blocks in EaTableT::pBlocks
typedef struct EaNodeT
{
    struct EaNodeT *pNext;          // +0x00 bucket chain / free list
    void *pValue;                   // +0x04
    void *pKey;                     // +0x08 the int key (the ..Int functions) or a string pointer; the text isn't copied
} EaNodeT;

// the table made by 0x2222B0 (0x24 bytes); the lobby code empties its tables with EaTablePop
typedef struct EaTableT
{
    int iCount;                     // +0x00 live nodes
    int iPop;                       // +0x04 EaTablePop cursor (bucket)
    int iIter;                      // +0x08 EaTableIterNext bucket index
    EaNodeT *pIter;                 // +0x0C EaTableIterNext next node
    int iBuckets;                   // +0x10
    EaNodeT **apBucket;             // +0x14
    void *pBlocks;                  // +0x18 chain of node blocks (first word = next block)
    EaNodeT *pFree;                 // +0x1C free node list
    int (*pfCompare)(const char *pNodeKey, const char *pKey); // +0x20 EaStrCmpI by default
} EaTableT;

typedef struct EaKeyT
{
    unsigned int aWord[5];          // a user's address: "$" and 16 hex digits of the user id, filled up with 0
} EaKeyT;

// the ping times of other players' Xboxes: a shared cache made by 0x222390 (ref counted, one per process at
// 0x41CFF8/0x41CFFC); 0x20-byte header, then uMax 0x20-byte entries
typedef struct PingRecordT
{
    EaKeyT key;                     // +0x00
    unsigned short uFlags;          // +0x14 0x8000 = to be pinged, 0x4000 = pinged, waits; 0x2000 = no answer; low 12 bits = ms
    unsigned char ucPingTime;          // +0x16 ucClock - 1 at the last ping
    unsigned char ucStamp;          // +0x17 ucClock - 1 when last asked for (PingManagerPingAddress) or pinged
    int iCallback;                      // +0x18 callback for each result, 0 = none
    int iCallbackArg;                      // +0x1C its last argument
} PingRecordT;

typedef struct PingManagerT
{
    unsigned int uMax;              // +0x00 entry count it was made for
    unsigned int uUsed;             // +0x04
    unsigned char ucClock;          // +0x08 seconds, wraps
    char aPad09[3];
    int iClockTick;                    // +0x0C the tick (0x243210) up to which ucClock has counted
    int iLastPingTick;                    // +0x10 tick of the last ping sent
    int iServerCallback;                     // +0x14 callback for the ping of EA's server, set by 0x2227F0
    int iServerCallbackArg;                     // +0x18 its last argument
    struct ProtoPingRefT *pPing;  // +0x1C the list of running pings (protoping.h), made by 0x2267E0, released by 0x226800
    PingRecordT aEntry[1];        // +0x20
} PingManagerT;

void EaTableDestroy(EaTableT *pTable);                                       // 0x221E80
int  EaTableGrow(EaTableT *pTable, int iNodes);                              // 0x221EC0
void *EaTablePop(EaTableT *pTable);                                          // 0x221F20
int  EaStrCmpI(const char *pA, const char *pB);                              // 0x221FC0
int  EaTableInsert(EaTableT *pTable, const char *pKey, void *pValue);        // 0x222010
void *EaTableFind(EaTableT *pTable, const char *pKey);                       // 0x222080
void *EaTableRemove(EaTableT *pTable, const char *pKey);                     // 0x2220D0
int  EaTableInsertInt(EaTableT *pTable, int iKey, void *pValue);             // 0x222130
void *EaTableFindInt(EaTableT *pTable, int iKey);                            // 0x2221A0
void *EaTableRemoveInt(EaTableT *pTable, int iKey);                          // 0x2221E0
void EaTableIterReset(EaTableT *pTable);                                     // 0x222230
void *EaTableIterNext(EaTableT *pTable, int *pKey);                          // 0x222240
EaTableT *EaTableCreate(int iNodes, int iBuckets);                           // 0x2222B0
PingManagerT *PingManagerCreate(int iEntries);                               // 0x222390
void PingManagerDestroy(PingManagerT *pCache);                               // 0x222410
int  PingManagerPingAddress(PingManagerT *pCache, const EaKeyT *pKey, int iCallback, int iCallbackArg);   // 0x222710
int  PingManagerPingServer(PingManagerT *pCache, int iAddr, int iCallback, int iCallbackArg);             // 0x2227F0
void PingManagerUpdate(PingManagerT *pCache);                                // 0x222450

#ifdef __cplusplus
}
#endif

#endif
