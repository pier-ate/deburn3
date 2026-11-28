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
int EaDnsQuery(void *pHandle, const char *pName, char *pText, int iFlag) { g_eaSink += (int)(long)pHandle + (int)(long)pName + (int)(long)pText + iFlag + 7; return g_eaSink; }   // 0x226860
int EaDnsPoll(void *pHandle, char *pName, int *piLen, void *pResult) { g_eaSink += (int)(long)pHandle + (int)(long)pName + *piLen + (int)(long)pResult + 8; return g_eaSink; }   // 0x2268C0
int TagFieldSetNumber(char *pRecord, int iLength, const char *pName, int iValue) { g_eaSink += (int)(long)pRecord + iLength + (int)(long)pName + iValue + 9; return g_eaSink; }
int TagFieldSetString(char *pRecord, int iLength, const char *pName, const char *pValue) { g_eaSink += (int)(long)pRecord + iLength + (int)(long)pName + (int)(long)pValue + 10; return g_eaSink; }
const char *TagFieldFind(const char *pRecord, const char *pName) { g_eaSink += (int)(long)pRecord + (int)(long)pName + 11; return pRecord; }
int TagFieldGetNumber(const char *pData, int iDefval) { g_eaSink += (int)(long)pData + iDefval + 12; return g_eaSink; }

}
