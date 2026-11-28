// Stand-ins for the callees of src/eaonline/eaonline_21c3e0.cpp (non-/GL, opaque calls).
#include <time.h>
#include "eaonline/cryptmd5.h"

int g_eaSinkTime;

extern "C" {

long CrtTime(long *pTime) { g_eaSinkTime += (int)(long)pTime + 1; return g_eaSinkTime; }

struct tm *gmtime(const long *pTime) { g_eaSinkTime += (int)(long)pTime + 2; return (struct tm *)g_eaSinkTime; }
struct tm *localtime(const long *pTime) { g_eaSinkTime += (int)(long)pTime + 3; return (struct tm *)g_eaSinkTime; }
void CryptMd5Init(CryptMd5T *pCtx) { g_eaSinkTime += (int)pCtx + 4; }
void CryptMd5Update(CryptMd5T *pCtx, const unsigned char *pData, int iLen) { g_eaSinkTime += (int)pCtx + (int)pData + iLen + 5; }
void CryptMd5Final(CryptMd5T *pCtx, char *pOut, int iLen) { g_eaSinkTime += (int)pCtx + (int)pOut + iLen + 6; }

}
