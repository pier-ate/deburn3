// EA online SDK: the buddy protocol client (.text 0x21C930-0x221320, config/tu_split_eaonline.csv ea14), the layer
// under BuddyApi (include/eaonline/buddyapi.h). Non-/GL C (tools/srcsets.py). Named BuddyClient* in C style: the game's
// own C++ CBuddyClient (src/cg1/online/online_007.cpp) is a different thing.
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

// the object the client holds at +0x08 (a connection helper; only its close entry at +0x0C is used, BuddyClientDestroy)
typedef struct BuddyPeerT
{
    void *apUnk[3];
    void (*pClose)(struct BuddyPeerT *pPeer);   // +0x0C
} BuddyPeerT;

typedef struct BuddyClientT
{
    void *(*pAlloc)(int iSize);     // +0x00
    void (*pRemoved)(void *pRec);   // +0x04 the free function (records dropped from the list, the client itself)
    BuddyPeerT *pPeer;              // +0x08
    struct ProtoAriesT *pAries;     // +0x0C the ProtoAries connection (ProtoAriesSend 0x221B40)
    int iState;                     // +0x10 connection state (7 = no event)
    int iUnk14;
    int iUnk18;
    int iSeq;                       // +0x1C request id counter
    int iAllowDots;                 // +0x20 names may contain '.'
    char aHost24[0xA4 - 0x24];      // +0x24 host name (BuddyClientConnect's second argument)
    int iUnkA4;                     // +0xA4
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
    char aUnk4D4[4];
    int iPresence;                  // +0x4D8
    unsigned int uUnk4DC;           // +0x4DC deadline of the next presence update
    int iMode4E0;                   // +0x4E0 last presence mode sent
    char aProduct[0x40];            // +0x4E4
    int iLangs;                     // +0x524
    short aLang[4];                 // +0x528
    char aTitle530[0x40];           // +0x530 product name (BuddyClientCreate)
    char aVersion570[0x40];         // +0x570 version string
    char aUnk5B0[0x6B0 - 0x5B0];
    char aUnk6B0[0x8C0 - 0x6B0];    // +0x6B0 resource text (LRSC / RSRC fields)
    unsigned int uFlags8C0;         // +0x8C0
    struct EaTableT *pTable;        // +0x8C4 name -> list node (include/eaonline/eaonline_221e80.h)
    struct LobbyListT *pList;       // +0x8C8
    int iUnk8CC;
    int iUnk8D0;
    void *pRosterUser;              // +0x8D4 roster event callback user (BuddyClientClear: event 'rost')
    BuddyClientEventT pRosterCb;    // +0x8D8
    char aUnk8DC[0x8E0 - 0x8DC];
    void *pEventUser;               // +0x8E0
    BuddyClientEventT pEvent;       // +0x8E4
    int iUnk8E8;
    int iUnk8EC;
    char aUnk8F0[0x904 - 0x8F0];
    BuddyReqSlotT aSlots[5];        // +0x904
    char aUnk968[0x9B8 - 0x968];
    int iDebugLevel;                // +0x9B8
    void *pDebugCb;                 // +0x9BC
    int iUnk9C0;                    // +0x9C0
    char aNames[21][0x27];          // +0x9C4 (name, 4-char tag at +0x11, resource at +0x16)
    char aUnkCF7[0xD64 - 0xCF7];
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
    char aUnk1C[0x50 - 0x1C];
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

#ifdef __cplusplus
}
#endif

#endif
