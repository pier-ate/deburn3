// Stand-ins for the callees of src/eaonline/lobbyapi.cpp (non-/GL, opaque calls with distinct bodies).
#include "eaonline/lobbyapi.h"

int g_eaSink;

extern "C" {

int LobbyApiLogout(LobbyApiT *pApi, int iCmd) { g_eaSink += (int)(long)pApi + iCmd + 10; return 0; }
void EaCacheDestroy(EaCacheT *pIdle) { g_eaSink += (int)(long)pIdle + 11; }
void ProtoAriesDestroy(ProtoAriesT *pProto) { g_eaSink += (int)(long)pProto + 12; }
void DirtyMemFree(void *pMem) { g_eaSink += (int)(long)pMem + 1; }
EaTableT *EaTableCreate(int iA, int iB) { g_eaSink += iA + iB + 2; return (EaTableT *)&g_eaSink; }
void *EaTablePop(EaTableT *pQueue) { g_eaSink += (int)(long)pQueue + 3; return &g_eaSink; }
void EaTableDestroy(EaTableT *pQueue) { g_eaSink += (int)(long)pQueue + 4; }
void LobbyListSetUser(LobbyListT *pList, void *pQueue) { g_eaSink += (int)(long)pList + (int)(long)pQueue + 5; }
void *LobbyListGetUser(LobbyListT *pList) { g_eaSink += (int)(long)pList + 6; return &g_eaSink; }
LobbyListT *LobbyListCreate(int iInitial, int iGrowA, int iGrowB) { g_eaSink += iInitial + iGrowA + iGrowB + 7; return 0; }
void LobbyListDestroy(LobbyListT *pList) { g_eaSink += (int)(long)pList + 8; }
void *LobbyListRemove(LobbyListT *pList, void **pNode) { g_eaSink += (int)(long)pList + (int)(long)pNode + 9; return &g_eaSink; }

}
