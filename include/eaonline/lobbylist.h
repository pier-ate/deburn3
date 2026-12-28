// EA online SDK: LobbyList, the sorted/filtered room and user lists of the lobby (0x21BEC0-0x21C3E0).
// The game declares these with `void *list` in
// include/cg1/lobbyclient.h (C linkage, so the parameter types do not have to agree).
#ifndef EAONLINE_LOBBYLIST_H
#define EAONLINE_LOBBYLIST_H

#ifdef __cplusplus
extern "C" {
#endif

// compare callback: (iSortA, iSortB, entry A data, entry B data), like qsort's
typedef int (*LobbyListSortT)(int iSortA, int iSortB, void *pA, void *pB);
// filter callback: (iFilterA, iFilterB, entry data); > 0 keeps the entry visible
typedef int (*LobbyListFilterT)(int iFilterA, int iFilterB, void *pData);

// the list: a table of node pointers (node[0] = the entry's data, or the next free node while unused). The first
// iCount table slots are the visible entries (sorted), up to iEntries the hidden ones (filtered out) and those added since
// the last LobbyListUpdate. The table has twice the room it needs: LobbyListUpdate puts the hidden ones aside there.
typedef struct LobbyListT
{
    int iGrowA;                 // +0x00 how many nodes the next block gets (LobbyListCreate: first iInitial, then iGrowA)
    int iGrowB;                 // +0x04 > 0: averaged with entries * 100 / iGrowB, so that a long list grows faster
    int iSortPass;              // +0x08 > 0: the list has to be filtered and sorted again
    int iFilterPass;            // +0x0C > 0: a record has changed, but not so that its place changes; no filter is involved
    int iSpare;                 // +0x10 free nodes / table slots left
    int iCount;                 // +0x14 entries shown (LobbyListCount)
    int iEntries;               // +0x18 entries held (LobbyListGet's bound)
    int iFilterB;               // +0x1C
    int iFilterA;               // +0x20
    LobbyListFilterT pFilter;   // +0x24
    int iSortB;                 // +0x28
    int iSortA;                 // +0x2C
    LobbyListSortT pSort;       // +0x30
    void *pUser;                // +0x34 LobbyListSetUser 0x21C3E0 (LobbyApiOpenList keeps its EaTableT here)
    void **pFree;               // +0x38 free node chain
    void **pChain;              // +0x3C allocated node blocks (chained through word 0)
    void ***pTable;             // +0x40 node table; **pTable[i] is entry i's data
} LobbyListT;

void *LobbyListFn_21C180(LobbyListT *pList, void **pHandle);                                        // 0x21C180 (the record of a node)
int   LobbyListTotal(LobbyListT *pList);                                                           // 0x1B35F0 (shared with getters of the game that do the same)
int   LobbyListCount(LobbyListT *pList);                                                           // 0x21C230
void *LobbyListGet(LobbyListT *pList, int iIndex);                                                 // 0x21C240
void  LobbyListSetSort(LobbyListT *pList, int iSortA, int iSortB, LobbyListSortT pSort);           // 0x21C270
void  LobbyListSetFilter(LobbyListT *pList, int iFilterA, int iFilterB, LobbyListFilterT pFilter); // 0x21C2A0
int   LobbyListAdvance(LobbyListT *pList, int bAdvance);                                           // 0x21C2D0 (marks for sorting)
int   LobbyListSetMode(LobbyListT *pList, int bAdvance);                                           // 0x21C2F0 (marks as changed)

int   LobbyListCompare(LobbyListT *pList, void ***ppA, void ***ppB);                                // 0x21BFC0
LobbyListT *LobbyListCreate(int iInitial, int iGrowA, int iGrowB);                                  // 0x21BFF0
void  LobbyListDestroy(LobbyListT *pList);                                                          // 0x21C030
void  LobbyListClear(LobbyListT *pList);                                                            // 0x21C070
void **LobbyListAdd(LobbyListT *pList, void *pData);                                                // 0x21C0C0
void  LobbyListNotify(LobbyListT *pList, int *pPrev, int iNew);                                     // 0x21C130
void *LobbyListRemoveAt(LobbyListT *pList, int iIndex);                                             // 0x21C190
void *LobbyListRemove(LobbyListT *pList, void **pNode);                                             // 0x21C200
int   LobbyListUpdate(LobbyListT *pList);                                                           // 0x21C310
// the next two sit in src/eaonline/eaonline_21c3e0.cpp (after LobbyList's .text, before NetTime)
void  LobbyListSetUser(LobbyListT *pList, void *pUser);                                             // 0x21C3E0
void *LobbyListGetUser(LobbyListT *pList);                                                          // 0x21C3F0

#ifdef __cplusplus
}
#endif

#endif
