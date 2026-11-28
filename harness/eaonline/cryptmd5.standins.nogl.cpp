// Stand-ins for the callees of src/eaonline/cryptmd5.cpp (non-/GL, opaque calls).
#include "eaonline/cryptmd5.h"

int g_eaSink;

extern "C" {

const char *g_pcMd5Hex = "0123456789abcdef";

void CryptMd5Transform(CryptMd5T *pCtx) { g_eaSink += (int)(long)pCtx + 1; }

}
