// EA online SDK: the buddy protocol client (.text 0x21C930-0x221320, config/tu_split_eaonline.csv ea14), the layer
// under BuddyApi (include/eaonline/buddyapi.h). Non-/GL C (tools/srcsets.py). Named BuddyClient* in C style: the game's
// own C++ CBuddyClient (src/cg1/online/C_vt_003AC6F8.cpp) is a different thing.
// Struct layout is from the field offsets the functions use; unknown gaps are named a<Name><offset>.
#ifndef EAONLINE_BUDDYCLIENT_H
#define EAONLINE_BUDDYCLIENT_H

#ifdef __cplusplus
extern "C" {
#endif

struct BuddyClientT;

// event callback: (client, event record, user)
typedef void (*BuddyClientEventT)(struct BuddyClientT *pClient, void *pEvent, void *pUser);

// the argument block the protocol handlers (0x21C9A0, 0x21D700, ...) receive by value after the client: the parsed
// record string last (BuddyClientReply passes its address on as the event)
typedef struct BuddyEventT
{
    int iA;
    int iB;
    int iC;
    int iD;
    int iE;
    const char *pRec;
} BuddyEventT;

typedef void (*BuddyReqReplyT)(struct BuddyClientT *pClient, void *pEvent, void *pArg);

// one outstanding request (5 slots at +0x904)
typedef struct BuddyReqSlotT
{
    int iTag;                       // +0x00 tag from the table at 0x3C5E28 (indexed by slot)
    int iId;                        // +0x04 request id (the client counter +0x1C after increment)
    int iTimeout;                   // +0x08 deadline: now + seconds * 1000 (0 = none)
    void *pArg;                     // +0x0C
    void (*pReply)(struct BuddyClientT *pClient, void *pEvent, void *pArg);  // +0x10 called with the reply
} BuddyReqSlotT;

// the object the client holds at +0x08: the host-name lookup of BuddyClientConnect (EaLookupCreate 0x2262E0 ->
// BuddyLookupCreate 0x221050, the same 0x5C-byte object as BuddyLookupT below); BuddyClientUpdate polls it
typedef struct BuddyPeerT
{
    int iStatus;                                // +0x00
    unsigned int uAddress;                      // +0x04 resolved address (ProtoAriesConnect)
    int (*pPoll)(struct BuddyPeerT *pPeer);     // +0x08 0 = pending, > 0 resolved, < 0 failed (0x220FC0)
    void (*pClose)(struct BuddyPeerT *pPeer);   // +0x0C
} BuddyPeerT;

struct BuddyRecT;
// roster change callback (+0x8E8): (client, record, what ('pget' / 'ginv'), argument, user)
typedef void (*BuddyClientChangeT)(struct BuddyClientT *pClient, struct BuddyRecT *pRec, int iWhat, int iArg, void *pUser);

typedef struct BuddyClientT
{
    void *(*pAlloc)(int iSize);     // +0x00
    void (*pRemoved)(void *pRec);   // +0x04 the free function (records dropped from the list, the client itself)
    BuddyPeerT *pPeer;              // +0x08
    struct ProtoAriesT *pAries;     // +0x0C the ProtoAries connection (ProtoAriesSend 0x221B40)
    int iState;                     // +0x10 connection state 0..7 (1 looking up, 2 lookup failed, 3 timed out, 5 online,
                                    // 6 dropped, 7 = no event / waiting to reconnect)
    int iUnk14;                     // +0x14 deadline of the connection attempt / the reconnect timer (0 = none)
    int iUnk18;                     // +0x18 server port
    int iSeq;                       // +0x1C request id counter
    int iAllowDots;                 // +0x20 names may contain '.'
    char aHost24[0xA4 - 0x24];      // +0x24 host name (BuddyClientConnect's second argument; a leading '*' = secure)
    int iUnkA4;                     // +0xA4 connect timeout in seconds
    char aDevice[0x128 - 0xA8];     // +0xA8 stored device token (BuddyClientDeviceId reads characters 0xC..0xF)
    char aBuf128[0x1A8 - 0x128];    // +0x128 (BuddyClientGetBuf)
    int iUnk1A8;
    int iUnk1AC;
    int iSku;                       // +0x1B0
    char aUnk1B4[0x1D4 - 0x1B4];
    char aName[0x100];              // +0x1D4
    char aLocale[0x100];            // +0x2D4
    char aUnk3D4[0x454 - 0x3D4];
    char aText454[0x80];            // +0x454 presence record text (RSRC, SHOW)
    int iUnk4D4;                    // +0x4D4
    int iPresence;                  // +0x4D8
    unsigned int uUnk4DC;           // +0x4DC deadline of the next presence update
    int iMode4E0;                   // +0x4E0 last presence mode sent
    char aProduct[0x40];            // +0x4E4
    int iLangs;                     // +0x524
    short aLang[4];                 // +0x528
    char aTitle530[0x40];           // +0x530 product name (BuddyClientCreate)
    char aVersion570[0x40];         // +0x570 version string
    char aLogin[0x100];             // +0x5B0 login record sent as 'AUTH' (PROD / VERS / PRES / USER / LKEY or PASS)
    char aUnk6B0[0x10];             // +0x6B0 resource text (LRSC / RSRC fields; BuddyClientConnect's resource)
    char aAddr6C0[0x8C0 - 0x6C0];   // +0x6C0 'EPGT' reply ADDR
    unsigned int uFlags8C0;         // +0x8C0 bit 0: 'EPGT' ENAB = "T"; bit 8 cleared by the reply
    struct EaTableT *pTable;        // +0x8C4 name -> list node (include/eaonline/eaonline_221e80.h)
    struct LobbyListT *pList;       // +0x8C8
    void *pMsgUser;                 // +0x8CC
    BuddyClientEventT pMsgCb;       // +0x8D0 'chat' / 'admn' messages (BuddyClientSet8D0)
    void *pRosterUser;              // +0x8D4 roster event callback user (BuddyClientClear: event 'rost')
    BuddyClientEventT pRosterCb;    // +0x8D8
    int iRosterLeft;                // +0x8DC 'ROST' records still to come ('RGET' SIZE)
    void *pEventUser;               // +0x8E0
    BuddyClientEventT pEvent;       // +0x8E4
    BuddyClientChangeT pChange;     // +0x8E8 (BuddyClientSet8E8)
    void *pChangeUser;              // +0x8EC
    char aInvite[0x904 - 0x8F0];    // +0x8F0 name of a pending game invite ('ginv' once that user's presence arrives)
    BuddyReqSlotT aSlots[9];        // +0x904 'addu' 'delu' 'send' 'user' 'brdc' 'epst' 'invt' 'ginv' 'ginv'
    int iDebugLevel;                // +0x9B8
    void *pDebugCb;                 // +0x9BC
    int iUnk9C0;                    // +0x9C0 'USCH' results still to come
    char aNames[21][0x27];          // +0x9C4 (name, 4-char tag at +0x11, resource at +0x16)
    char cUnkCF7;
    int iRosterDone;                // +0xCF8 the roster arrived complete
    char aXboxName[0x64];           // +0xCFC (BuddyXboxGetName after 'AUTH')
    int iTitleId;                   // +0xD60 'AUTH' TIID
    struct BuddyXboxT *pXbox;       // +0xD64 the Xbox friends wrapper (buddyxbox)
    int iXboxOn;                    // +0xD68
} BuddyClientT;

// one XDK socket wrapper node (list head 0x41CFE4, free chain 0x41CFE8)
typedef struct BuddySockT
{
    struct BuddySockT *pNext;       // +0x00
    struct BuddySockT *pNextFree;   // +0x04
    int iFamily;                    // +0x08
    int iType;                      // +0x0C
    int iProto;                     // +0x10
    char cConnected;                // +0x14
    char aUnk15[3];
    int iSocket;                    // +0x18
    char aUnk1C[0x40 - 0x1C];
    int iLastRun;                   // +0x40 time of the last pIdle call, -1 while it runs
    unsigned int uPeriod;           // +0x44 ms between two calls (0 = never)
    int iIdleArg;                   // +0x48
    void (*pIdle)(struct BuddySockT *pSock, int iZero, int iArg);   // +0x4C called by the idle callback 0x220830
} BuddySockT;

// name-lookup object made by 0x221050 (0x5C bytes): handlers at +0x08 / +0x0C
typedef struct BuddyLookupT
{
    int iStatus;                    // +0x00 1 resolved, -2 failed
    unsigned int uAddress;          // +0x04
    void *pHandlerA;                // +0x08 0x220FC0
    void *pFree;                    // +0x0C 0x221020
    char aName[0x40];               // +0x10
    void *pHandle;                  // +0x50 XDK handle (closed first)
    int iTask;                      // +0x54
    int iUnk58;
} BuddyLookupT;

struct LobbyListT;

// The client's public functions (src/eaonline/buddyclient.cpp), called by BuddyApi (src/eaonline/buddyapi.cpp).
// Requests take (reply callback, its argument, timeout in seconds); some of them ignore the trailing arguments
// BuddyApi passes (ea17e: declared with them, so both sides agree).
BuddyClientT *BuddyClientCreate(void *(*pAlloc)(int), void (*pFree)(void *), const char *pProduct, const char *pVersion); // 0x21DD10
char *BuddyClientGetBuf(BuddyClientT *pClient);                     // 0x21DDD0 (the login name "user/resource")
void BuddyClientSetDebug(BuddyClientT *pClient, int iLevel, void *pCb); // 0x21DDE0
int BuddyClientSetProduct(BuddyClientT *pClient, const char *pTitle, int iSku, const char *pLocale, int iAllowDots, int iUnk); // 0x21DE00
void BuddyClientClear(BuddyClientT *pClient);                       // 0x21DE90
struct LobbyListT *BuddyClientRosterOpen(BuddyClientT *pClient, BuddyClientEventT pCallback, void *pUser); // 0x21DF60 (the roster list)
struct BuddyRecT *BuddyClientFind(BuddyClientT *pClient, const char *pName); // 0x21E1A0
int BuddyClientAdd(BuddyClientT *pClient, const char *pName, BuddyReqReplyT pReply, void *pArg, int iSeconds); // 0x21E1E0
const char *BuddyClientNameAt(BuddyClientT *pClient, int iIndex);   // 0x21E2D0
void BuddyClientResetLogin(BuddyClientT *pClient);                  // 0x21E300
void BuddyClientSetUnk(BuddyClientT *pClient, const char *pName);   // 0x21E320
void BuddyClientLogin(BuddyClientT *pClient, const char *pPass, const char *pLocale); // 0x21E350
void BuddyClientSetPresence(BuddyClientT *pClient, int iPresence);  // 0x21E390
int BuddyClientSendIdle(BuddyClientT *pClient, const char *pRes, int iPres, int iDelay); // 0x21E3A0
int BuddyClientSend(BuddyClientT *pClient, const char *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds);      // 0x21E490
int BuddyClientBroadcast(BuddyClientT *pClient, const char *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds); // 0x21E4C0
void BuddyClientSet8D0(BuddyClientT *pClient, BuddyClientEventT pCb, void *pUser);  // 0x21E550 message handler
void BuddyClientSet8E8(BuddyClientT *pClient, BuddyClientChangeT pCb, void *pUser); // 0x21E570 roster change handler
int BuddyClientDisconnect(BuddyClientT *pClient);                   // 0x21E5F0
void BuddyClientDestroy(BuddyClientT *pClient);                     // 0x21EB80
int BuddyClientConnect(BuddyClientT *pClient, const char *pHost, int iPort, int iTimeout, const char *pUser,
                       const char *pResource, BuddyClientEventT pEvent, void *pEventUser); // 0x21EBD0
int BuddyClientUpdateRec(BuddyClientT *pClient, struct BuddyRecT *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds);  // 0x21EFA0
int BuddyClientBlockRec(BuddyClientT *pClient, struct BuddyRecT *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds);   // 0x21F210
int BuddyClientAction(BuddyClientT *pClient, struct BuddyRecT *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds,
                      int iArg);                                    // 0x21F290 (reads only the record)
int BuddyClientRosterSend(BuddyClientT *pClient, struct BuddyRecT *pRec, BuddyReqReplyT pReply, void *pArg,
                          int iSeconds);                            // 0x21F320 (reads only the record)
int BuddyClientDropRec(BuddyClientT *pClient, struct BuddyRecT *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds);    // 0x21F3A0
unsigned int BuddyClientUpdate(BuddyClientT *pClient);              // 0x21F630 (returns the client clock)
int BuddyClientRequest(BuddyClientT *pClient, struct BuddyRecT *pRec, int iKind, BuddyReqReplyT pReply, void *pArg,
                       int iSeconds);                               // 0x2202C0
int BuddyClientInviteReply(BuddyClientT *pClient, struct BuddyRecT *pRec, int iAnswer, BuddyReqReplyT pReply,
                           void *pArg, int iSeconds, int iUnused);  // 0x220460 (reads only the first 3)
BuddyLookupT *BuddyLookupCreate(const char *pName, int iTimeout);   // 0x221050 (name or dotted quad, timeout in ms)

#ifdef __cplusplus
}
#endif

#endif
