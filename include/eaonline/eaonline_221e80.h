// EA online SDK: the SDK's hash table (string and int keys), the shared address cache and their helpers
// (.text 0x221E80-0x222820, config/tu_split_eaonline.csv ea16). Non-/GL C (tools/srcsets.py). ea5b.
// 0x222450 (704 bytes, ADDR tag user) is not done.
#ifndef EAONLINE_221E80_H
#define EAONLINE_221E80_H

#ifdef __cplusplus
extern "C" {
#endif

// chained node, 12 bytes, carved out of the blocks in EaTableT::pBlocks
typedef struct EaNodeT
{
    struct EaNodeT *pNext;          // +0x00 bucket chain / free list
    void *pValue;                   // +0x04
    void *pKey;                     // +0x08 string pointer (EaTable*Str) or the int key
} EaNodeT;

// the table made by 0x2222B0 (0x24 bytes); also used as a pop-queue (EaTablePop) by the lobby code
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
    unsigned int aWord[5];          // the 20-byte key (a socket-address like record)
} EaKeyT;

// shared cache made by 0x222390 (ref counted, one per process at 0x41CFF8/0x41CFFC); 0x20-byte header, then
// uMax 0x20-byte entries
typedef struct EaCacheEntryT
{
    EaKeyT key;                     // +0x00
    unsigned short uFlags;          // +0x14 0x8000 = fresh; 0x2000 = failed; low 12 bits = result
    unsigned char ucAge16;          // +0x16
    unsigned char ucStamp;          // +0x17 ucClock - 1 when touched
    int iArg0;                      // +0x18
    int iArg1;                      // +0x1C
} EaCacheEntryT;

typedef struct EaCacheT
{
    unsigned int uMax;              // +0x00 entry count it was made for
    unsigned int uUsed;             // +0x04
    unsigned char ucClock;          // +0x08
    char aPad09[3];
    int iTick0C;                    // +0x0C 0x243210() at creation
    int iTick10;                    // +0x10
    int iArg14;                     // +0x14 set by 0x2227F0
    int iArg18;                     // +0x18
    void *pHandle;                  // +0x1C 0x2267E0() resource, released by 0x226800
    EaCacheEntryT aEntry[1];        // +0x20
} EaCacheT;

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
EaCacheT *EaCacheCreate(int iEntries);                                       // 0x222390
void EaCacheDestroy(EaCacheT *pCache);                                       // 0x222410
int  EaCacheTouch(EaCacheT *pCache, const EaKeyT *pKey, int iArg0, int iArg1); // 0x222710
int  EaCacheStart(EaCacheT *pCache, int iArg, int iArg14, int iArg18);       // 0x2227F0
void EaCacheUpdate(EaCacheT *pCache);                                        // 0x222450 (ea15a)

#ifdef __cplusplus
}
#endif

#endif
