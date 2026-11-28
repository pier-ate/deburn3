// Stand-ins for the callees of src/eaonline/lobbylist.cpp (non-/GL, opaque calls).
// The original addresses are 0x1B9070 DirtyMemAlloc, 0x1B9050 DirtyMemFree, 0x222AE0 (qsort with a context).
#include "eaonline/lobbylist.h"

extern "C" {

void *DirtyMemAlloc(int iSize)
{
    return (void *)(long)iSize;
}

void DirtyMemFree(void *pMem)
{
    (void)pMem;
}

void EaSortCtx(void *pCtx, void *pBase, int iCount, int iSize, int (*pCmp)(LobbyListT *, void ***, void ***))
{
    (void)pCtx; (void)pBase; (void)iCount; (void)iSize; (void)pCmp;
}

}
