// Stand-ins for the callees of src/eaonline/lobbytracker.cpp (non-/GL, opaque calls with distinct bodies).
#include "eaonline/lobbytracker.h"

int g_eaSink;

extern "C" {

void DirtyMemFree(void *pMem) { g_eaSink += (int)(long)pMem + 1; }
void *EaMemCpy(void *pDst, const void *pSrc, int iSize) { g_eaSink += (int)(long)pSrc + iSize + 2; return pDst; }

}
