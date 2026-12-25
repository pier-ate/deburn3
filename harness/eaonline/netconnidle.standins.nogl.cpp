// Stand-ins for the callees of src/eaonline/netconnidle.cpp that live outside it (non-/GL, plain cdecl). (p4x)
#include "eaonline/netconnxbox.h"

extern "C" {

volatile int g_eaSink;

unsigned int NetTick(void) { return g_eaSink + 0x1234; }             // 0x243210
int NetConnStatus(unsigned int uSelect, void *pBuf, int iBufSize) { g_eaSink = uSelect + (int)pBuf + iBufSize; return g_eaSink; }   // 0x2155A0

}
