// Driver for src/eaonline/buddyclient.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/buddyclient.h"
#include "eaonline/buddyapi.h"

extern "C" {
unsigned int BuddyAttrBits(BuddyClientT *pClient, BuddyEventT ev);
int BuddyClientConnect(BuddyClientT *pClient, const char *pHost, int iPort, int iTimeout, const char *pUser,
                       const char *pResource, BuddyClientEventT pEvent, void *pEventUser);   // 0x21EBD0
int BuddyClientUpdateRec(BuddyClientT *pClient, BuddyRecT *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds);   // 0x21EFA0
int BuddyClientDropRec(BuddyClientT *pClient, BuddyRecT *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds);     // 0x21F3A0
unsigned int BuddyClientUpdate(BuddyClientT *pClient);                                                               // 0x21F630
void BuddyClientInitLists(BuddyClientT *pClient);
void BuddyClientReply(BuddyClientT *pClient, BuddyEventT ev, int iSlot);
BuddyRecT *BuddyClientAddRec(BuddyClientT *pClient, const BuddyRecT *pRec);
unsigned int BuddyClientClearFlags(BuddyClientT *pClient, const char *pName, unsigned int uMask);
char *BuddyClientGetBuf(BuddyClientT *pClient);
void BuddyClientSetDebug(BuddyClientT *pClient, int iLevel, void *pCb);
int BuddyClientSetProduct(BuddyClientT *pClient, const char *pTitle, int iSku, const char *pLocale, int iAllowDots, int iUnk);
int BuddyClientCheckName(const BuddyClientT *pClient, const char *pName);
BuddyRecT *BuddyClientFind(BuddyClientT *pClient, const char *pName);
const char *BuddyClientNameAt(BuddyClientT *pClient, int iIndex);
void BuddyClientResetLogin(BuddyClientT *pClient);
void BuddyClientSetUnk(BuddyClientT *pClient, const char *pName);
void BuddyClientLogin(BuddyClientT *pClient, const char *pPass, const char *pLocale);
void BuddyClientSetPresence(BuddyClientT *pClient, int iPresence);
int BuddyClientSend(BuddyClientT *pClient, int iA, int iB, int iC, int iD);
void BuddyClientSet8D0(BuddyClientT *pClient, BuddyClientEventT pCb, void *pUser);
void BuddyClientSet8E8(BuddyClientT *pClient, BuddyClientChangeT pCb, void *pUser);
int BuddyClientFn21F210(BuddyClientT *pClient, BuddyRecT *pRec, int iA, int iB, int iC);
int BuddyClientFn21F320(BuddyClientT *pClient, int iArg);
int BuddyClientFn21F290(BuddyClientT *pClient, BuddyRecT *pRec);
struct BuddySockAddrT;
int BuddySockConnect(BuddySockT *pSock, const BuddySockAddrT *pAddr, int iLen);
BuddySockT *BuddySockAccept(BuddySockT *pSock, void *pAddr, unsigned int *pLen);
int BuddySockSend(BuddySockT *pSock, const void *pBuf, unsigned int uLen, int iUnused, const BuddySockAddrT *pTo, int iToLen);
int BuddySockRecv(BuddySockT *pSock, void *pBuf, int iSize, unsigned int uFlags, unsigned char *pFrom, int *pFromLen);
struct BuddyCharRangeT;
int BuddyUtf8ToAnsi(char *pDst, int iDstLen, const char *pSrc, char cDefault, const BuddyCharRangeT *pTable);
int BuddyHexParse(__int64 *pValue, unsigned int uLength, const unsigned char *pText);
int BuddyHexFormat(char *pDst, const unsigned __int64 *pValue);
void SocketCreate(int iArg);
BuddySockT *BuddySockCreate(int iFamily, int iType, int iProto);
int BuddySockClose(BuddySockT *pSock);
int BuddyXboxControl(int iTag, int iA, int iB);
void BuddyLookupFree(BuddyLookupT *pLookup);
int SocketDestroy(void);
unsigned int BuddyLocalIp(void);
void BuddyClientClear(BuddyClientT *pClient);
void BuddyClientDestroy(BuddyClientT *pClient);
unsigned short BuddyClientDeviceId(BuddyClientT *pClient);
int BuddyClientSendRaw(BuddyClientT *pClient, int iTag, const char *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds);
int BuddyClientBroadcast(BuddyClientT *pClient, const char *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds);
BuddyClientT *BuddyClientCreate(void *(*pAlloc)(int), void (*pFree)(void *), const char *pProduct, const char *pVersion);
int BuddyClientApplyFlags(BuddyClientT *pClient, BuddyRecT *pRec, unsigned int uNew, unsigned int uOld);
int BuddyClientDisconnect(BuddyClientT *pClient);
int BuddyClientAdd(BuddyClientT *pClient, const char *pName, BuddyReqReplyT pReply, void *pArg, int iSeconds);
int BuddyClientSendReply(BuddyClientT *pClient, const char *pUser, int iTag, const char *pAnswer, int iPres, int iId);
int BuddyClientRequest(BuddyClientT *pClient, BuddyRecT *pRec, int iKind, BuddyReqReplyT pReply, void *pArg, int iSeconds);
int BuddyClientInviteReply(BuddyClientT *pClient, BuddyRecT *pRec, int iAnswer);
int BuddyClientReconnect(BuddyClientT *pClient, int iNow);
BuddyLookupT *BuddyLookupCreate(const char *pName, int iTimeout);
int BuddyClientAddReply(BuddyClientT *pClient, BuddyEventT ev);
int BuddyClientSendIdle(BuddyClientT *pClient, const char *pRes, int iPres, int iDelay);
struct LobbyListT *BuddyClientRosterOpen(BuddyClientT *pClient, BuddyClientEventT pCallback, void *pUser);   // 0x21DF60
}

BuddyClientT g_eaClient;
BuddyRecT g_eaRec;
__int64 g_eaValue;
char g_eaText[0x40];

extern "C" __declspec(dllexport) void HarnessEntry()
{
    BuddyEventT ev0 = { 1, 2, 3, 4, 5, g_eaText };
    BuddyAttrBits(&g_eaClient, ev0);
    BuddyClientConnect(&g_eaClient, g_eaText, 80, 30, g_eaText + 8, g_eaText + 16, 0, g_eaText + 24);
    BuddyClientUpdateRec(&g_eaClient, &g_eaRec, 0, g_eaText, 7);
    BuddyClientDropRec(&g_eaClient, &g_eaRec, 0, g_eaText, 7);
    BuddyClientUpdate(&g_eaClient);
    BuddyClientInitLists(&g_eaClient);
    BuddyEventT ev = { 1, 2, 3, 4, 5, g_eaText };
    BuddyClientReply(&g_eaClient, ev, 2);
    BuddyClientAddRec(&g_eaClient, &g_eaRec);
    BuddyClientClearFlags(&g_eaClient, g_eaText, 0x10);
    BuddyClientGetBuf(&g_eaClient);
    BuddyClientSetDebug(&g_eaClient, 1, 0);
    BuddyClientSetProduct(&g_eaClient, "a", 1, "enus", 1, 2);
    BuddyClientCheckName(&g_eaClient, g_eaText);
    BuddyClientFind(&g_eaClient, g_eaText);
    BuddyClientNameAt(&g_eaClient, 1);
    BuddyClientResetLogin(&g_eaClient);
    BuddyClientSetUnk(&g_eaClient, g_eaText);
    BuddyClientLogin(&g_eaClient, "a", "en");
    BuddyClientSetPresence(&g_eaClient, 1);
    BuddyClientSend(&g_eaClient, 1, 2, 3, 4);
    BuddyClientSet8D0(&g_eaClient, (BuddyClientEventT)1, (void *)2);
    BuddyClientSet8E8(&g_eaClient, (BuddyClientChangeT)1, (void *)2);
    BuddyClientFn21F210(&g_eaClient, &g_eaRec, 1, 2, 3);
    BuddyClientFn21F320(&g_eaClient, 1);
    BuddyClientFn21F290(&g_eaClient, &g_eaRec);
    BuddyUtf8ToAnsi(g_eaText, 0x40, g_eaText + 0x20, 0x3F, (const BuddyCharRangeT *)g_eaText);
    BuddyHexParse(&g_eaValue, 9, (const unsigned char *)g_eaText);
    BuddyHexFormat(g_eaText, (const unsigned __int64 *)&g_eaValue);
    SocketCreate(1);
    BuddySockT *sock = BuddySockCreate(2, 1, 0);
    BuddySockConnect(sock, (const BuddySockAddrT *)g_eaText, 16);
    BuddySockAccept(sock, g_eaText, (unsigned int *)&g_eaValue);
    BuddySockSend(sock, g_eaText, 8, 0, (const BuddySockAddrT *)g_eaText, 16);
    BuddySockRecv(sock, g_eaText, 0x20, 0x20, (unsigned char *)g_eaText, (int *)&g_eaValue);
    BuddySockClose(sock);
    BuddyXboxControl(1, 2, 3);
    BuddyLookupFree((BuddyLookupT *)&g_eaClient);
    SocketDestroy();
    BuddyClientSendRaw(&g_eaClient, 'SEND', g_eaText, 0, g_eaText, 3);
    BuddyClientBroadcast(&g_eaClient, g_eaText, 0, g_eaText, 3);
    BuddyLocalIp();
    BuddyClientClear(&g_eaClient);
    BuddyClientDestroy(&g_eaClient);
    BuddyClientDeviceId(&g_eaClient);
    BuddyClientCreate(0, 0, g_eaText, g_eaText + 0x20);
    BuddyClientApplyFlags(&g_eaClient, &g_eaRec, 0x8000000, 0x10000000);
    BuddyClientDisconnect(&g_eaClient);
    BuddyClientAdd(&g_eaClient, g_eaText, 0, g_eaText, 3);
    BuddyClientSendReply(&g_eaClient, g_eaText, 'GRSP', g_eaText + 8, 1, 9);
    BuddyClientRequest(&g_eaClient, &g_eaRec, 2, 0, g_eaText, 7);
    BuddyClientInviteReply(&g_eaClient, &g_eaRec, 1);
    BuddyClientReconnect(&g_eaClient, 1);
    BuddyLookupCreate(g_eaText, 0x7530);
    BuddyEventT ev2 = { 1, 2, 3, 4, 5, g_eaText };
    BuddyClientAddReply(&g_eaClient, ev2);
    BuddyClientSendIdle(&g_eaClient, g_eaText, 2, 5);
    BuddyClientRosterOpen(&g_eaClient, 0, g_eaText);
}
