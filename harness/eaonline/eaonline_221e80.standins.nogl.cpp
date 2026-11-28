// Stand-ins for the callees of src/eaonline/eaonline_221e80.cpp (non-/GL, opaque calls; distinct bodies).
int g_eaSink;

extern "C" {

extern const unsigned char g_aEaCharMap[256];
const unsigned char g_aEaCharMap[256] = { 0, 1, 2, 3 };

void *DirtyMemAlloc(unsigned int uSize) { g_eaSink += uSize + 1; return &g_eaSink; }
void DirtyMemFree(void *pMem) { g_eaSink += (int)(long)pMem + 2; }
int NetConnElapsed(void) { g_eaSink += 3; return g_eaSink; }
void *EaDnsCreate(void) { g_eaSink += 4; return &g_eaSink; }
void EaDnsDestroy(void *pHandle) { g_eaSink += (int)(long)pHandle + 5; }
int EaDnsAddHost(void *pHandle, int iArg, int iA, int iB) { g_eaSink += (int)(long)pHandle + iArg + iA + iB + 6; return g_eaSink; }

}
