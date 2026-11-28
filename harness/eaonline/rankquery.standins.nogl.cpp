// Stand-ins for the callees of src/eaonline/rankquery.cpp (non-/GL, opaque calls; distinct bodies).
#include "eaonline/rankquery.h"

int g_eaSink;

extern "C" {

void *DirtyMemAlloc(int iSize) { g_eaSink += iSize + 1; return &g_eaSink; }
void DirtyMemFree(void *pMem) { g_eaSink += (int)(long)pMem + 2; }
void LobbyApiCloseList(void *pApi, int iSlot, void *pList) { g_eaSink += (int)(long)pApi + iSlot + (int)(long)pList + 3; }

}
