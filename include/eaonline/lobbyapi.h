// EA online SDK: LobbyApi, the lobby connection object (0x215A30-0x219020).
#ifndef EAONLINE_LOBBYAPI_H
#define EAONLINE_LOBBYAPI_H

#include "eaonline/lobbylist.h"
#include "eaonline/lobbygame.h"         // LobbyApiGameT
#include "eaonline/hashtable.h"         // EaTableT, PingManagerT
#include "eaonline/protoaries.h"        // ProtoAriesT

#ifdef __cplusplus
extern "C" {
#endif

struct LobbyApiT;

enum { LOBBYEVENT_NO_ERROR = 0 };       // LobbyApiEventT::iArg of a reply when all is well

// what a handler / list callback / request callback receives
typedef struct LobbyApiEventT
{
    int iId;                    // +0x00 request id (LobbyApiRequest's result), 0 for unsolicited events (but the first request's id is 0 too)
    int iKind;                  // +0x04 0 each message of the server, 1 chat, 2 list changed, 3 connection ('conn' / 'disc'),
                                //       4 news from the server ('move', 'user', 'game', 'play', ..), 5 each LobbyApiUpdate while
                                //       the state is not 'offl'
    int iCmd;                   // +0x08 4cc ('ping', 'conn', 'disc', 'move', ...) or the list slot (kind 2)
    int iArg;                   // +0x0C a reply: 0 or the 4cc of the error ('news' number n: 'new0' + n); 'disc': the reason; chat: its
                                //       flags; -1 = ping timeout
    void *pData;                // +0x10 tag record / LobbyListT * / room name
} LobbyApiEventT;

typedef void (*LobbyApiCallbackT)(struct LobbyApiT *pApi, LobbyApiEventT *pEvent, void *pUser);

typedef struct LobbyApiHandlerT
{
    int iCmd;                   // event kind this handler takes (LobbyApiEventT::iKind 0..5), -1 = free slot
    void *pCallback;            // handler function (LobbyApiCallbackT)
    void *pUser;                // its user pointer
} LobbyApiHandlerT;

typedef struct LobbyApiListSlotT
{
    EaTableT *pTable;           // +0 finds a record of the list by its number or name; 0 = the slot is closed. The list knows
                                //    it too (LobbyListSetUser 0x21C3E0)
    LobbyListT *pList;          // +4 the slot's LobbyList
    int iCallback;                  // +8 the slot's LobbyApiCallbackT (called with a kind-2 event when the list changed)
    int iCallbackArg;                  // +0xC its user pointer
    int iUnk10;                 // +0x10
} LobbyApiListSlotT;

// a pending request (0x5C bytes, DirtyMemAlloc; the list at LobbyApiT +0x1288, 'ping's kept at the tail);
// LobbyApiOnce 0x216D50 reuses the shape for its one-shot handler records ('once')
typedef struct LobbyApiReqT
{
    char aAddr[0x14];           // +0x00 'ping': the address text (compared as 20 bytes)
    int iId;                    // +0x14 request id (LobbyApiT::iNextId) / 'once': the handler id
    int iCmd;                   // +0x18 4cc of the request
    int iTime;                  // +0x1C tick when sent
    int iUnk20;                 // +0x20
    int iExpire;                // +0x24 'ping': timeout tick
    char aUnk28[8];             // +0x28
    char aName[0x20];           // +0x30 'ping': the pinged user's name
    LobbyApiCallbackT pCallback;    // +0x50 0 = cancelled (LobbyApiCancel 0x217010)
    void *pUser;                // +0x54
    struct LobbyApiReqT *pNext; // +0x58
} LobbyApiReqT;

// LobbyApiUserDecode 0x217070 output (0x1B0 bytes): a user record ('self' at LobbyApiT +0xD58)
typedef struct LobbyApiUserT
{
    int iIdent;                 // +0x000 I
    int iFlags;                 // +0x004 F (bit 21: ourselves)
    char aName[0x10];           // +0x008 N ('pers' = +0xD60)
    char aPing[8];              // +0x018 P: the ping in ms as text, LobbyApiUpdatePing writes the measured one
    unsigned int uAddr;         // +0x020 A
    int iRank;                  // +0x024 R, probably not the room but the rank: the game shows it so (GetPlayerRank)
    char aStats[0x84];          // +0x028 S
    char aExtra[0x84];          // +0x0AC X
    int iG;                     // +0x130 G: the game he is in, 0 = none
    int iAttr;                  // +0x134 AT (flags)
    unsigned char aColor[4];    // +0x138 CL (9-bit RGB expanded, LobbyApiExpandColor 0x216C90)
    int iLevel;                 // +0x13C LV
    int iMode;                  // +0x140 MD
    int iWT;                    // +0x144 WT (-1)
    int iWI;                    // +0x148 WI (-1)
    char aUS[4][0x10];          // +0x14C US list items (',')
    int iHW;                    // +0x18C HW
    int iRP;                    // +0x190 RP
    char aRP[4];                // +0x194 "%03d" of RP
    char aMAddr[0x14];          // +0x198 MA: "$" and the user id in hex (else the 8 bytes of uAddr and iRank in hex)
    unsigned int uLAddr;        // +0x1AC LA
} LobbyApiUserT;

// a '+uss' or '+ust' record as 0x216000 reads it (0xBC bytes): a set of users, probably; no server
typedef struct LobbyApiUserSetT
{
    int iIdent;                 // +0x00 I
    int iT;                     // +0x04 T
    int iSFlags;                // +0x08 SF
    int iCFlags;                // +0x0C CF
    char aO[0x10];              // +0x10 O
    int iS;                     // +0x20 S
    char aName[0x10];           // +0x24 N
    char aD[0x44];              // +0x34 D
    char aP[0x44];              // +0x78 P
} LobbyApiUserSetT;

typedef struct LobbyApiT
{
    ProtoAriesT *pProto;                    // +0x00 the packet transport (ProtoAriesDestroy 0x221470)
    PingManagerT *pPing;                        // +0x04 the shared ping cache (PingManagerCreate 0x222390 / PingManagerDestroy 0x222410)
    int iState;                             // +0x08 4cc: 'offl' not connected, 'init' about to connect, 'rdir' to the redirector,
                                            //       'conn' to the lobby server, 'skey' waits for the key, 'idle' connected,
                                            //       'auth' / 'acct' signed in / account made; 'term' is tested but never set
    int iDeadline;                          // +0x0C tick by which the server must have sent something (else 'time' logout)
    int iLastTick;                          // +0x10 tick of the previous LobbyApiUpdate
    unsigned int uPingTime;                 // +0x14 next server ping tick (LobbyApiPingDone 0x215EB0), 0 = off
    int iPingResult;                        // +0x18 last ping of EA's server in ms, -1 none
    int iPingTries;                         // +0x1C pings of EA's server in a row that failed
    int iPingIndex;                        // +0x20 the user of list slot 1 whose ping LobbyApiUpdatePing asks for next
    int iConnectTimeout;                           // +0x24 ms to reach the redirector in: 120000, or LobbyApiConnect's last argument. From
                                            //       the first packet on iIdleTimeout counts
    int iIdleTimeout;                         // +0x28 ms the server may be silent: 60000
    int iRequestTimeout;                         // +0x2C ms a request may wait for its answer: 30000
    char aKey[0x10];                        // +0x30 'skey' reply SKEY: the key PASS is enciphered with (empty: aMask is used)
    char aVers[0x100];                      // +0x40 VERS record (LobbyApiCreate)
    char aAutd[0x200];                      // +0x140 'autd': the last 'auth' reply
    char aPerd[0x200];                      // +0x340 'perd': the last 'pers' reply
    char aConf[0x804];                      // +0x540 'conf': the server's configuration (its news number 7)
    char aUser[0x14];                       // +0xD44 'user' / 'acct'
    LobbyApiUserT Self;                     // +0xD58 'self' ('pers' = Self.aName)
    int iRoomId;                            // +0xF08
    int iRoomFlags;                         // +0xF0C
    char aRoom[0x24];                       // +0xF10 'room'
    char aRoomC[0x2C];                      // +0xF34 '+who' C field (TagFieldGetStruct "l*")
    LobbyApiListSlotT aList[16];            // +0xF60 0 rooms (+rom/+pop), 1 users in the room (+usr), 2 ranks (+rnk),
                                            //        4 games (+gam), 5 open games (+agm), 6-9 'snap' channels (+snp), 10 user
                                            //        sets (+uss), 11-14 members of our user sets (+usm); 3 and 15 not used
    int iPort;                              // +0x10A0 lobby server port (redirector '@dir' PORT)
    unsigned int uServAddr;                 // +0x10A4 lobby server address ('@dir' ADDR)
    int iRedirPort;                             // +0x10A8 redirector port (LobbyApiConnect; +1 for a '*' secure name)
    int iSess;                              // +0x10AC '@dir' SESS (sent back as MASK when aMask was used)
    char aMask[0x40];                       // +0x10B0 '@dir' MASK: the key for PASS while aKey is empty (TagFieldSetCrypt)
    unsigned int uAddr;                     // +0x10F0 'auth' reply ADDR (our address as the server sees it)
    unsigned int uLocalAddr;                // +0x10F4 ProtoAriesStatus 'ladr' at '@dir'
    int iMore;                              // +0x10F8 'sele' MORE (1 after 'skey')
    int iSnapChan;                          // +0x10FC 'snap' reply CHAN (6..9: the list slot of the '+snp' rows)
    int iSnapSeq;                           // +0x1100 'snap' requests outstanding
    int iSlots;                             // +0x1104 'sele' SLOTS
    LobbyApiHandlerT aHandler[32];          // +0x1108 message handlers (id | 0x1000 returned to the caller)
    LobbyApiReqT *pReqList;                 // +0x1288 pending requests
    int iReqCount;                          // +0x128C pending 'ping' requests; always 0, nothing makes any
    int iCreate1290;                        // +0x1290 LobbyApiCreate's second argument; never read
    int iCreate1294;                        // +0x1294 LobbyApiCreate's third argument; never read
    int iNextId;                            // +0x1298 request id counter (31 bits)
    unsigned int uServerTime;               // +0x129C server clock, seconds ('~png' REF; TagFieldGetTime(0, 0) at create)
    unsigned int uClockTick;                // +0x12A0 tick the clock was last advanced
    unsigned int uClockMs;                  // +0x12A4 milliseconds not yet in uServerTime
    LobbyApiUserSetT aUserSet[4];                 // +0x12A8 our user sets ('+ust'), no statistics; iIdent 0 = free
    int iStats;                             // +0x1598 'serv' record: 'sele' STATS != 0
    int iStatsValid;                        // +0x159C '+sst' seen
    int aServStat[6];                       // +0x15A0 '+sst' UIL UIR UIG GIP GCR GCM
    char aHostName[0x40];                   // +0x15B8 LobbyApiConnect's server name ('*' first = secure)
} LobbyApiT;

// a '+rom' row of list slot 0 (0x10C bytes)
typedef struct LobbyApiRoomInfoT
{
    int iIdent;                 // +0x00 I
    int iUnk04;
    int iFlags;                 // +0x08 F (bit 16: private)
    int iL;                     // +0x0C L
    int iCount;                 // +0x10 T (users)
    char aCount[4];             // +0x14 "%d" of iCount
    char aOpen[4];              // +0x18 "Yes" / "No" (F bit 16)
    char aName[0x24];           // +0x1C N
    char aHost[0x10];           // +0x40 H
    char aDesc[0x84];           // +0x50 D
    char aPing[8];              // +0xD4 P: "~%dms" / "---"
    unsigned int uAddr;         // +0xDC A
    char aC[0x2C];              // +0xE0 C (TagFieldGetStruct "l*")
} LobbyApiRoomInfoT;

// a '+rnk' / '+snp' row (0xA0 bytes)
typedef struct LobbyApiRankT
{
    int iValue;                 // +0x00 '+rnk' A / '+snp' P
    int iRank;                  // +0x04 '+snp' R
    int iFlags;                 // +0x08 '+snp': 4 = O, 1 = ourselves
    char aName[0x10];           // +0x0C N (the table key)
    char aStats[0x84];          // +0x1C S
} LobbyApiRankT;

int   LobbyApiSetHandler(LobbyApiT *pApi, int iCmd, void *pCallback, void *pUser);                  // 0x216290 (slot | 0x1000, -1 full)
int   LobbyApiDelHandler(LobbyApiT *pApi, int iHandler);                                              // 0x2162F0 (drops a handler)
LobbyListT *LobbyApiOpenList(LobbyApiT *pApi, int iSlot, int iCallback, int iCallbackArg);           // 0x216330
void  LobbyApiCloseList(LobbyApiT *pApi, int iSlot, LobbyListT *pList);                              // 0x2163B0
void  LobbyApiDestroy(LobbyApiT *pApi);                                                              // 0x216EF0
void *LobbyApiGetRecord(LobbyApiT *pApi, int iTag);                                                  // 0x216460
int   LobbyApiDisconnect(LobbyApiT *pApi, int iCmd);                                                     // 0x216190 (state 'offl', 'disc' event)
int   LobbyApiRequest(LobbyApiT *pApi, int iCmd, const char *pRecord, LobbyApiCallbackT pCallback, void *pUser); // 0x216500 (id, -1 state, -2 memory)
void  LobbyApiGameDecode(LobbyApiGameT *pRoom, const char *pRecord);                                 // 0x216810
void  LobbyApiExpandColor(unsigned char *pRgba, int iColor);                                         // 0x216C90
int   LobbyApiOnce(LobbyApiT *pApi, int iKind, LobbyApiCallbackT pCallback, void *pUser);            // 0x216D50
LobbyApiT *LobbyApiCreate(const char *pVers, int iArg2, int iArg3);                                  // 0x216E10
int   LobbyApiConnect(LobbyApiT *pApi, const char *pName, int iPort, LobbyApiCallbackT pCallback, void *pUser, int iTimeout); // 0x216F50
int   LobbyApiCancel(LobbyApiT *pApi, int iId);                                                      // 0x217010
void  LobbyApiUserDecode(LobbyApiUserT *pUser, const char *pRecord);                                 // 0x217070
void  LobbyApiUpdate(LobbyApiT *pApi);                                                              // 0x217360 (the message pump)

#ifdef __cplusplus
}
#endif

#endif
