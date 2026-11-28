// EA online SDK: LobbyApi, the lobby connection object (.text 0x215A30-0x219020, config/tu_split_eaonline.csv ea5).
// Non-/GL C (tools/srcsets.py). Only the fields ea2b read are named.
#ifndef EAONLINE_LOBBYAPI_H
#define EAONLINE_LOBBYAPI_H

#include "eaonline/lobbylist.h"
#include "eaonline/eaonline_221e80.h"   // EaTableT, EaCacheT
#include "eaonline/protoaries.h"        // ProtoAriesT

#ifdef __cplusplus
extern "C" {
#endif

typedef struct LobbyApiHandlerT
{
    int iCmd;                   // 4cc of the message this handler takes, -1 = free slot
    void *pCallback;            // handler function
    void *pUser;                // its user pointer
} LobbyApiHandlerT;

typedef struct LobbyApiListSlotT
{
    EaTableT *pQueue;           // +0 table made by EaTableCreate(1000, 2000), shared with the list through 0x21C3E0
    LobbyListT *pList;          // +4 the slot's LobbyList
    int iArg0;                  // +8
    int iArg1;                  // +0xC
    int iUnk10;                 // +0x10
} LobbyApiListSlotT;

typedef struct LobbyApiT
{
    ProtoAriesT *pProto;                    // +0x00 the packet transport (ProtoAriesDestroy 0x221470)
    EaCacheT *pIdle;                        // +0x04 the shared address cache (EaCacheCreate 0x222390 / EaCacheDestroy 0x222410)
    char aUnk0008[0xF60 - 8];
    LobbyApiListSlotT aList[16];            // +0xF60
    char aUnk10A0[0x1108 - 0x10A0];
    LobbyApiHandlerT aHandler[32];          // +0x1108 message handlers (id | 0x1000 returned to the caller)
    char aUnk1288[0x12A0 - 0x1288];
} LobbyApiT;

int   LobbyApiSetHandler(LobbyApiT *pApi, int iCmd, void *pCallback, void *pUser);                  // 0x216290 (slot | 0x1000, -1 full)
int   LobbyApiDelHandler(LobbyApiT *pApi, int iHandler);                                              // 0x2162F0 (drops a handler)
LobbyListT *LobbyApiOpenList(LobbyApiT *pApi, int iSlot, int iArg0, int iArg1);                      // 0x216330
void  LobbyApiCloseList(LobbyApiT *pApi, int iSlot, LobbyListT *pList);                              // 0x2163B0
void  LobbyApiDestroy(LobbyApiT *pApi);                                                              // 0x216EF0
void *LobbyApiGetRecord(LobbyApiT *pApi, int iTag);                                                  // 0x216460

#ifdef __cplusplus
}
#endif

#endif
