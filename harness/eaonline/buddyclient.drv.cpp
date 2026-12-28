// Driver for src/eaonline/buddyclient.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/buddyclient.h"
#include "eaonline/buddyapi.h"

extern "C" {
// the public functions are declared in include/eaonline/buddyclient.h (ea17e)
unsigned int BuddyAttrBits(BuddyClientT *pClient, BuddyEventT ev);
void BuddyClientInitLists(BuddyClientT *pClient);
void BuddyClientReply(BuddyClientT *pClient, BuddyEventT ev, int iSlot);
BuddyRecT *BuddyClientAddRec(BuddyClientT *pClient, const BuddyRecT *pRec);
unsigned int BuddyClientClearFlags(BuddyClientT *pClient, const char *pName, unsigned int uMask);
int BuddyClientCheckName(const BuddyClientT *pClient, const char *pName);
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
int BuddySockControl(BuddySockT *pSock, int iSelect, void *pBuf, int iLen);
int SocketControl(int iTag, int iA, int iB, int iC);
void BuddyLookupFree(BuddyLookupT *pLookup);
int SocketDestroy(void);
unsigned int BuddyLocalIp(void);
unsigned short BuddyClientRandomSeed(BuddyClientT *pClient);
int BuddyClientSendRaw(BuddyClientT *pClient, int iTag, const char *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds);
int BuddyClientApplyFlags(BuddyClientT *pClient, BuddyRecT *pRec, unsigned int uNew, unsigned int uOld);
int BuddyClientSendReply(BuddyClientT *pClient, const char *pUser, int iTag, const char *pAnswer, int iPres, int iId);
int BuddyClientReconnect(BuddyClientT *pClient, int iNow);
int BuddyClientUserFoundReply(BuddyClientT *pClient, BuddyEventT ev);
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
    BuddyClientResource(&g_eaClient);
    BuddyClientSetDebug(&g_eaClient, 1, 0);
    BuddyClientSetProduct(&g_eaClient, "a", 1, "enus", 1, 2);
    BuddyClientCheckName(&g_eaClient, g_eaText);
    BuddyClientFind(&g_eaClient, g_eaText);
    BuddyClientNameAt(&g_eaClient, 1);
    BuddyClientPresInit(&g_eaClient);
    BuddyClientPresSame(&g_eaClient, g_eaText);
    BuddyClientPresDiff(&g_eaClient, "a", "en");
    BuddyClientSetPresence(&g_eaClient, 1);
    BuddyClientSend(&g_eaClient, (const char *)1, (BuddyReqReplyT)2, (void *)3, 4);
    BuddyClientSetMsgCallback(&g_eaClient, (BuddyClientEventT)1, (void *)2);
    BuddyClientSetChangeCallback(&g_eaClient, (BuddyClientChangeT)1, (void *)2);
    BuddyClientBuddyInvite(&g_eaClient, &g_eaRec, (BuddyReqReplyT)1, (void *)2, 3);
    BuddyClientJoinGame(&g_eaClient, (BuddyRecT *)1, 0, 0, 0);
    BuddyClientGameInvite(&g_eaClient, &g_eaRec, 0, 0, 0, 0);
    BuddyUtf8ToAnsi(g_eaText, 0x40, g_eaText + 0x20, 0x3F, (const BuddyCharRangeT *)g_eaText);
    BuddyHexParse(&g_eaValue, 9, (const unsigned char *)g_eaText);
    BuddyHexFormat(g_eaText, (const unsigned __int64 *)&g_eaValue);
    SocketCreate(1);
    BuddySockT *sock = BuddySockCreate(2, 1, 0);
    BuddySockConnect(sock, (const BuddySockAddrT *)g_eaText, 16);
    BuddySockAccept(sock, g_eaText, (unsigned int *)&g_eaValue);
    BuddySockSend(sock, g_eaText, 8, 0, (const BuddySockAddrT *)g_eaText, 16);
    BuddySockRecv(sock, g_eaText, 0x20, 0x20, (unsigned char *)g_eaText, (int *)&g_eaValue);
    BuddySockControl(sock, 'peer', g_eaText, 16);
    BuddySockClose(sock);
    SocketControl(1, 2, 3, 0);
    BuddyLookupFree((BuddyLookupT *)&g_eaClient);
    SocketDestroy();
    BuddyClientSendRaw(&g_eaClient, 'SEND', g_eaText, 0, g_eaText, 3);
    BuddyClientBroadcast(&g_eaClient, g_eaText, 0, g_eaText, 3);
    BuddyLocalIp();
    BuddyClientClear(&g_eaClient);
    BuddyClientDestroy(&g_eaClient);
    BuddyClientRandomSeed(&g_eaClient);
    BuddyClientCreate(0, 0, g_eaText, g_eaText + 0x20);
    BuddyClientApplyFlags(&g_eaClient, &g_eaRec, 0x8000000, 0x10000000);
    BuddyClientDisconnect(&g_eaClient);
    BuddyClientFindUsers(&g_eaClient, g_eaText, 0, g_eaText, 3);
    BuddyClientSendReply(&g_eaClient, g_eaText, 'GRSP', g_eaText + 8, 1, 9);
    BuddyClientRespondBuddy(&g_eaClient, &g_eaRec, 2, 0, g_eaText, 7);
    BuddyClientRespondGame(&g_eaClient, &g_eaRec, 1, 0, 0, 0, 0);
    BuddyClientReconnect(&g_eaClient, 1);
    BuddyLookupCreate(g_eaText, 0x7530);
    BuddyEventT ev2 = { 1, 2, 3, 4, 5, g_eaText };
    BuddyClientUserFoundReply(&g_eaClient, ev2);
    BuddyClientSendIdle(&g_eaClient, g_eaText, 2, 5);
    BuddyClientRosterOpen(&g_eaClient, 0, g_eaText);
}
