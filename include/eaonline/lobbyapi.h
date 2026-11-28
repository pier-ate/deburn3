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

struct LobbyApiT;

// what a handler / list callback / request callback receives (ea8e)
typedef struct LobbyApiEventT
{
    int iId;                    // +0x00 request id (LobbyApiRequest's result), 0 for unsolicited events
    int iKind;                  // +0x04 0 request reply, 2 list changed, 3 connection ('conn' / 'disc'), 4 room ('move'), ...
    int iCmd;                   // +0x08 4cc ('ping', 'conn', 'disc', 'move', ...) or the list slot (kind 2)
    int iArg;                   // +0x0C reason / argument (the logout command, -1 = ping timeout)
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
    EaTableT *pQueue;           // +0 table made by EaTableCreate(1000, 2000), shared with the list through 0x21C3E0
    LobbyListT *pList;          // +4 the slot's LobbyList
    int iArg0;                  // +8 the slot's LobbyApiCallbackT (called with a kind-2 event when the list changed)
    int iArg1;                  // +0xC its user pointer
    int iUnk10;                 // +0x10
} LobbyApiListSlotT;

// a pending request (0x5C bytes, DirtyMemAlloc; the list at LobbyApiT +0x1288, 'ping's kept at the tail);
// LobbyApiOnce 0x216D50 reuses the shape for its one-shot handler records ('once')
typedef struct LobbyApiReqT
{
    char aAddr[0x14];           // +0x00 'ping': the address text (compared as 20 bytes)
    int iId;                    // +0x14 request id (LobbyApiT::iNextId) / 'once': the handler id
    int iCmd;                   // +0x18 4cc of the request
    int iTime;                  // +0x1C ProtoAries tick when sent
    int iUnk20;                 // +0x20
    int iExpire;                // +0x24 'ping': timeout tick
    char aUnk28[8];             // +0x28
    char aName[0x20];           // +0x30 'ping': the pinged user's name
    LobbyApiCallbackT pCallback;    // +0x50 0 = cancelled (LobbyApiCancel 0x217010)
    void *pUser;                // +0x54
    struct LobbyApiReqT *pNext; // +0x58
} LobbyApiReqT;

// LobbyApiRoomDecode 0x216810 output (0x4E0 bytes): a room / game record from the server
typedef struct LobbyApiOppT
{
    int iId;                    // +0x00 OPIDn
    char aName[0x10];           // +0x04 OPPOn
    unsigned int uAddr;         // +0x14 ADDRn
    unsigned int uLAddr;        // +0x18 LADDRn
    char aMAddr[0x1C];          // +0x1C MADDRn
    int iPart;                  // +0x38 OPPARTn
    int iFlag;                  // +0x3C OPFLAGn
    char aParam[0x24];          // +0x40 OPPARAMn
} LobbyApiOppT;

typedef struct LobbyApiPartT
{
    int iSize;                  // +0x00 PARTSIZEn
    char aParams[0x24];         // +0x04 PARTPARAMSn
} LobbyApiPartT;

typedef struct LobbyApiRoomT
{
    int iIdent;                 // +0x000 IDENT
    char aName[0x24];           // +0x004 NAME
    char aSelf[0x10];           // +0x028 SELF
    char aHost[0x10];           // +0x038 HOST
    int iRoom;                  // +0x048 ROOM
    char aSess[0x40];           // +0x04C SESS (or "<opp0>-<opp1>-<when>")
    char aParams[0x84];         // +0x08C PARAMS
    int iCustFlags;             // +0x110 CUSTFLAGS
    int iSysFlags;              // +0x114 SYSFLAGS
    int iMinSize;               // +0x118 MINSIZE
    int iMaxSize;               // +0x11C MAXSIZE
    int iSeed;                  // +0x120 SEED
    unsigned int uWhen;         // +0x124 WHEN
    char aAuth[0x40];           // +0x128 AUTH
    int iNumPart;               // +0x168 NUMPART
    LobbyApiPartT aPart[2];     // +0x16C
    int iCount;                 // +0x1BC COUNT
    LobbyApiOppT aOpp[8];       // +0x1C0 COUNT entries
} LobbyApiRoomT;

// LobbyApiUserDecode 0x217070 output (0x1B0 bytes): a user record ('self' at LobbyApiT +0xD58)
typedef struct LobbyApiUserT
{
    int iIdent;                 // +0x000 I
    int iFlags;                 // +0x004 F
    char aName[0x10];           // +0x008 N ('pers' = +0xD60)
    char aPers[8];              // +0x018 P
    unsigned int uAddr;         // +0x020 A
    int iRoom;                  // +0x024 R
    char aStats[0x84];          // +0x028 S
    char aExtra[0x84];          // +0x0AC X
    int iG;                     // +0x130 G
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
    char aMAddr[0x14];          // +0x198 MA (else BuddyHexFormat of uAddr/iRoom)
    unsigned int uLAddr;        // +0x1AC LA
} LobbyApiUserT;

// 0x216000's output (0xBC bytes)
typedef struct LobbyApiServT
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
} LobbyApiServT;

typedef struct LobbyApiT
{
    ProtoAriesT *pProto;                    // +0x00 the packet transport (ProtoAriesDestroy 0x221470)
    EaCacheT *pIdle;                        // +0x04 the shared address cache (EaCacheCreate 0x222390 / EaCacheDestroy 0x222410)
    int iState;                             // +0x08 4cc: 'offl', 'init', 'rdir', 'conn', 'skey', 'idle', 'auth', 'acct', 'term'
    int iDeadline;                          // +0x0C tick by which the server must have sent something (else 'time' logout)
    int iLastTick;                          // +0x10 tick of the previous LobbyApiUpdate
    unsigned int uPingTime;                 // +0x14 next server ping tick (LobbyApiPingDone 0x215EB0), 0 = off
    int iPingResult;                        // +0x18 last ping result, -1 none
    int iPingTries;                         // +0x1C
    int iPollIndex;                         // +0x20 LobbyApiIdle's round-robin index into list slot 1
    int iTimeout;                           // +0x24 120000 (LobbyApiConnect's last argument)
    int iTimeout28;                         // +0x28 60000
    int iTimeout2C;                         // +0x2C 30000
    char aKey[0x10];                        // +0x30 password cipher key (empty: plain PASS)
    char aVers[0x100];                      // +0x40 VERS record (LobbyApiCreate)
    char aAutd[0x200];                      // +0x140 'autd'
    char aPerd[0x200];                      // +0x340 'perd'
    char aConf[0x804];                      // +0x540 'conf' ('new7' event text)
    char aUser[0x14];                       // +0xD44 'user' / 'acct'
    LobbyApiUserT Self;                     // +0xD58 'self' ('pers' = Self.aName)
    int iRoomId;                            // +0xF08
    int iRoomFlags;                         // +0xF0C
    char aRoom[0x24];                       // +0xF10 'room'
    char aRoomC[0x2C];                      // +0xF34 '+who' C field (TagFieldGetStruct "l*")
    LobbyApiListSlotT aList[16];            // +0xF60 0 rooms (+rom/+pop), 1 users in the room (+usr), 2 ranks (+rnk),
                                            //        4 games (+gam), 5 open games (+agm), 6-9 'snap' channels (+snp), 10 (+uss)
    int iPort;                              // +0x10A0 lobby server port (redirector '@dir' PORT)
    unsigned int uServAddr;                 // +0x10A4 lobby server address ('@dir' ADDR; also pinged through EaCacheStart)
    int iPort2;                             // +0x10A8 redirector port (LobbyApiConnect; +1 for a '*' secure name)
    int iSess;                              // +0x10AC '@dir' SESS (sent back as MASK)
    char aMask[0x40];                       // +0x10B0 '@dir' MASK (the PASS cipher key, TagFieldSetCrypt)
    unsigned int uAddr;                     // +0x10F0 'auth' reply ADDR (our address as the server sees it)
    unsigned int uLocalAddr;                // +0x10F4 ProtoAriesStatus 'ladr' at '@dir'
    int iMore;                              // +0x10F8 'sele' MORE (1 after 'skey')
    int iSnapChan;                          // +0x10FC 'snap' reply CHAN (6..9: the list slot of the '+snp' rows)
    int iSnapSeq;                           // +0x1100 'snap' requests outstanding
    int iSlots;                             // +0x1104 'sele' SLOTS
    LobbyApiHandlerT aHandler[32];          // +0x1108 message handlers (id | 0x1000 returned to the caller)
    LobbyApiReqT *pReqList;                 // +0x1288 pending requests
    int iReqCount;                          // +0x128C pending 'ping' requests
    int iCreate1290;                        // +0x1290 LobbyApiCreate's second argument
    int iCreate1294;                        // +0x1294 LobbyApiCreate's third argument
    int iNextId;                            // +0x1298 request id counter (31 bits)
    unsigned int uServerTime;               // +0x129C server clock, seconds ('~png' REF; TagFieldGetTime(0, 0) at create)
    unsigned int uClockTick;                // +0x12A0 tick the clock was last advanced
    unsigned int uClockMs;                  // +0x12A4 milliseconds not yet in uServerTime
    LobbyApiServT aStat[4];                 // +0x12A8 '+ust' rows by IDENT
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
LobbyListT *LobbyApiOpenList(LobbyApiT *pApi, int iSlot, int iArg0, int iArg1);                      // 0x216330
void  LobbyApiCloseList(LobbyApiT *pApi, int iSlot, LobbyListT *pList);                              // 0x2163B0
void  LobbyApiDestroy(LobbyApiT *pApi);                                                              // 0x216EF0
void *LobbyApiGetRecord(LobbyApiT *pApi, int iTag);                                                  // 0x216460
int   LobbyApiLogout(LobbyApiT *pApi, int iCmd);                                                     // 0x216190 (state 'offl', 'disc' event)
int   LobbyApiRequest(LobbyApiT *pApi, int iCmd, const char *pRecord, LobbyApiCallbackT pCallback, void *pUser); // 0x216500 (id, -1 state, -2 memory)
void  LobbyApiRoomDecode(LobbyApiRoomT *pRoom, const char *pRecord);                                 // 0x216810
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
