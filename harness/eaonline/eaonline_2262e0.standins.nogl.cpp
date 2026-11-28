// Stand-ins for the callees of src/eaonline/eaonline_2262e0.cpp (non-/GL, opaque calls with distinct bodies).
// CryptMd5Init/Update/Final (0x225550/0x225580/0x2255E0) come from the real cryptmd5.cpp stand-ins if linked; here opaque.
#include "eaonline/eaonline_2262e0.h"
#include "eaonline/cryptmd5.h"

int g_eaSink2262E0;

extern "C" {

void EaCipherInit(EaCipherT *pState, const unsigned char *pKey, int iKeyLen, int iIter) { g_eaSink2262E0 += (int)(long)pState + (int)(long)pKey + iKeyLen + iIter + 1; }   // 0x226970
void EaCipherApply(EaCipherT *pState, unsigned char *pData, int iLen) { g_eaSink2262E0 += (int)(long)pState + (int)(long)pData + iLen + 2; }                           // 0x226AD0
void *BuddyLookupCreate(int iA, int iB) { g_eaSink2262E0 += iA + iB + 3; return &g_eaSink2262E0; }                                                                      // 0x221050
void CryptMd5Init(CryptMd5T *pCtx) { g_eaSink2262E0 += (int)(long)pCtx + 4; }                                                                                          // 0x225550
void CryptMd5Update(CryptMd5T *pCtx, const unsigned char *pData, int iLen) { g_eaSink2262E0 += (int)(long)pCtx + (int)(long)pData + iLen + 5; }                        // 0x225580
void CryptMd5Final(CryptMd5T *pCtx, char *pOut, int iLen) { g_eaSink2262E0 += (int)(long)pCtx + (int)(long)pOut + iLen + 6; }                                          // 0x2255E0

}
