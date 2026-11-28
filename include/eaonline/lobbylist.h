// EA online SDK: LobbyList, the sorted/filtered room and user lists of the lobby (.text 0x21BEC0-0x21C3E0,
// config/tu_split_eaonline.csv ea11). Non-/GL C (tools/srcsets.py). The game declares these with `void *list` in
// include/cg1/lobbyclient.h (C linkage, so the parameter types do not have to agree; merge item ea1-1).
#ifndef EAONLINE_LOBBYLIST_H
#define EAONLINE_LOBBYLIST_H

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*LobbyListSortT)(void *pList, void *pUser, const char *pA, const char *pB);
typedef int (*LobbyListFilterT)(void *pList, void *pUser, const int *pEntry);

// the list header (fields the ea1 pilot reads; the rest unknown)
typedef struct LobbyListT
{
    int aUnk00[2];
    int iSortPass;              // +0x08 bumped by LobbyListAdvance, set when the sort changes
    int iFilterPass;            // +0x0C bumped by LobbyListSetMode
    int iUnk10;
    int iCount;                 // +0x14 entries shown (LobbyListCount)
    int iEntries;               // +0x18 entries held (LobbyListGet's bound)
    int iFilterB;               // +0x1C
    int iFilterA;               // +0x20
    LobbyListFilterT pFilter;   // +0x24
    int iSortB;                 // +0x28
    int iSortA;                 // +0x2C
    LobbyListSortT pSort;       // +0x30
    int aUnk34[3];
    void ***pTable;             // +0x40 entry handles; *pTable[i] is entry i's record
} LobbyListT;

void *LobbyListFn_21C180(LobbyListT *pList, void **pHandle);                                        // 0x21C180 (ea1: placeholder)
int   LobbyListCount(LobbyListT *pList);                                                           // 0x21C230
void *LobbyListGet(LobbyListT *pList, int iIndex);                                                 // 0x21C240
void  LobbyListSetSort(LobbyListT *pList, int iSortA, int iSortB, LobbyListSortT pSort);           // 0x21C270
void  LobbyListSetFilter(LobbyListT *pList, int iFilterA, int iFilterB, LobbyListFilterT pFilter); // 0x21C2A0
int   LobbyListAdvance(LobbyListT *pList, int bAdvance);                                           // 0x21C2D0
int   LobbyListSetMode(LobbyListT *pList, int bAdvance);                                           // 0x21C2F0

#ifdef __cplusplus
}
#endif

#endif
