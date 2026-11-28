// Stand-ins for the callees of src/eaonline/rankquery.cpp (non-/GL, opaque calls; distinct bodies).
#include "eaonline/rankquery.h"

int g_eaSink;

extern "C" {

void *DirtyMemAlloc(int iSize) { g_eaSink += iSize + 1; return &g_eaSink; }
void DirtyMemFree(void *pMem) { g_eaSink += (int)(long)pMem + 2; }
void LobbyApiCloseList(void *pApi, int iSlot, void *pList) { g_eaSink += (int)(long)pApi + iSlot + (int)(long)pList + 3; }
int DirtyGetCount(void *pList) { g_eaSink += (int)(long)pList + 4; return g_eaSink; }
void *LobbyListGet(void *pList, int iIndex) { g_eaSink += (int)(long)pList + iIndex + 5; return &g_eaSink; }
void LobbyApiCancelRequest(void *pApi, void *pPending) { g_eaSink += (int)(long)pApi + (int)(long)pPending + 6; }

}
