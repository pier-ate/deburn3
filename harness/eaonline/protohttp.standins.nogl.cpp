// Stand-ins for the callees of src/eaonline/protohttp.cpp (non-/GL, opaque calls; distinct bodies so the linker
// does not fold them).
#include "eaonline/protohttp.h"

int g_eaSink;

extern "C" {

void *ProtoSslCreate(void) { g_eaSink += 1; return &g_eaSink; }
void ProtoSslDestroy(void *pSsl) { g_eaSink += (int)(long)pSsl + 2; }
void *DirtyMemAlloc(int iSize) { g_eaSink += iSize + 3; return &g_eaSink; }
void DirtyMemFree(void *pMem) { g_eaSink += (int)(long)pMem + 4; }
void ProtoHttpUpdate(ProtoHttpT *pHttp) { g_eaSink += (int)(long)pHttp + 5; }

}
