// Stand-ins for the callees of src/eaonline/lobbysession.cpp (non-/GL, opaque calls; distinct bodies so the linker
// does not fold them).
#include "eaonline/lobbysession.h"

int g_eaSink;

extern "C" {

void LobbyApiFn_2162F0(void *pApi, int hReq)
{
    g_eaSink += (int)(long)pApi + hReq + 1;
}

void EaFree(void *pMem)
{
    g_eaSink += (int)(long)pMem + 2;
}

}
