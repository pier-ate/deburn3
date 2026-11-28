// EA online SDK: BuddyApi, the public layer of the buddy (messenger/presence) client (.text 0x210DE0-0x213000,
// config/tu_split_eaonline.csv ea1). Non-/GL C (tools/srcsets.py). The game's view of the API is
// include/cg1/buddyclient.h (opaque BuddyApiRefT / BuddyRosterT); this is the library's own layout.
#ifndef EAONLINE_BUDDYAPI_H
#define EAONLINE_BUDDYAPI_H

#ifdef __cplusplus
extern "C" {
#endif

// Record of one buddy (the roster entry's payload); a name string starts it.
// 8-aligned (ea11e: callers with a BuddyRecT local align their frame, `and esp,-8`, 0x211960 / 0x211DA0 / 0x2125F0,
// and so do the client's 0x21D550 / 0x21E6E0 / 0x21E8C0); ea14e: the fields are written by BuddyClientParsePresence
// 0x21CCF0, which leaves no room for the 8-byte member ea11e guessed at +0xE8, so the 8-byte member shares +0x100
// with pEntry (`__declspec(align(8))` cannot be used: BuddyRecT is passed by value, error C2719).
typedef struct BuddyRecT
{
    char aName[0x21];               // +0x00 user name
    char aLang[0x14];               // +0x21 language name (BuddyLangFind)
    char aStatus[0x50];             // +0x35 the PROD field of the presence (product status text)
    char aPresence[0x29];           // +0x85 TITL: the title being played (0x211380; "Server Missing Title")
    char aExtra[0x40];              // +0xAE EXTR (only with a PROD field: flag 0x2000)
    char aUnkEE[2];
    int iMsg;                       // +0xF0 STAT EX value (0x211460 reads it)
    char aLangCode[3];              // +0xF4 the two-letter language code of the status text, NUL
    signed char cState;             // +0xF7 SHOW index (s_apShow: DISC CHAT AWAY XA DND PASS)
    unsigned int uFlags;            // +0xF8 bit 2 pending, 9 flag, 13 joinable, 18 invited, 19 blocked, 25 kind
    int iUnkFC;
    union
    {
        struct BuddyEntryT *pEntry; // +0x100 the roster entry that wraps this record
        __int64 iAlign;             // (only makes the record 8-aligned; see above)
    };
} BuddyRecT;                        // 0x108 bytes (8-aligned; the client copies 0x108)

struct BuddyApiT;

typedef struct BuddyEntryT
{
    BuddyRecT *pRec;                // +0x00
    unsigned short usNewMsg;        // +0x04 set to 1 when a chat message is queued (0x212C60)
    unsigned short usUnk06;
    unsigned short usUnk08;
    unsigned short usMark;          // +0x0A mark bits (0x211610 clears them)
    void *pMsgs;                   // +0x0C message list (a LobbyListT; count through the shared list getter 0x1B35F0)
    struct BuddyApiT *pOwner;       // +0x10
} BuddyEntryT;

// Callbacks: msg/event/state/roster handlers take the API first and the user value last.
typedef void (*BuddyApiCallbackT)(struct BuddyApiT *pApi, int iA, int iB, void *pUser);
// Roster change handler (+0x58): the entry and the flag that changed (1 = roster reload, 0x4000000 = invite...).
typedef void (*BuddyRosterCallbackT)(struct BuddyApiT *pApi, BuddyEntryT *pEntry, int iWhat, void *pUser);

// A client message / request reply (0x18 bytes; queued copies live in BuddyEntryT::pMsgs).
typedef struct BuddyMsgT
{
    int iType;                      // +0x00 four-character code ('chat', 'addu', 'auth', 'conn', ...)
    int iArg04;                     // +0x04 'conn': connection state 0..6
    int iCode;                      // +0x08 result / reason ('full' -> -5; 'auth': 0, 'auth', 'user', 'netw', ...)
    unsigned int uTime;             // +0x0C receive time (0x211150 picks the oldest)
    unsigned int uFlags;            // +0x10 bit 0 read
    const char *pText;              // +0x14 tagged record
} BuddyMsgT;

typedef struct BuddyApiT
{
    void *(*pAlloc)(int iSize);     // +0x00 allocator (DirtyMemAlloc 0x1B9070)
    void (*pFree)(void *pMem);      // +0x04 releases an allocation (DirtyMemFree 0x1B9050)
    struct BuddyClientT *pClient;   // +0x08 buddy protocol client (include/eaonline/buddyclient.h)
    int iUnk0C;
    int iUnk10;                     // +0x10 (-1 = unset)
    int iUnk14;
    void *pRoster;                  // +0x18 roster list (a LobbyListT)
    void *pMsgUser;                 // +0x1C
    BuddyApiCallbackT pMsgCb;       // +0x20
    void *pEventUser;               // +0x24
    BuddyApiCallbackT pEventCb;     // +0x28
    void *pFindUser;                // +0x2C (set by 0x211920)
    BuddyApiCallbackT pFindCb;      // +0x30
    void *pStateUser;               // +0x34
    BuddyApiCallbackT pStateCb;     // +0x38
    int iState;                     // +0x3C
    int iUnk40;                     // +0x40
    void *pSort;                    // +0x44 roster sort callback
    void *pDebugCb;                 // +0x48
    int iUnk4C;
    int iMsgTotal;                  // +0x50 queued messages over all entries
    unsigned int uTick;             // +0x54 client clock from the last BuddyApiFlush (0x21F630)
    BuddyRosterCallbackT pRosterCb; // +0x58
    void *pRosterUser;              // +0x5C
    BuddyRosterCallbackT pPgetCb;   // +0x60 'pget' handler (0x2127F0)
    void *pPgetUser;                // +0x64
    unsigned int uInviteTime;       // +0x68 deadline of the pending game invite (0 = none)
    char aInviteName[0x20];         // +0x6C its sender
    int iUnk8C;                     // +0x8C passed to the client's game-invite requests
    int iLimit90;                   // +0x90 request limit for flag 4
    int iLimit94;                   // +0x94 for flag 0x100000
    int iLimit98;                   // +0x98 for flag 0x200
    int iMsgLimit;                  // +0x9C queued-message limit (100)
    int iUnkA0;
    int iTextMax;                   // +0xA4 longest chat text (200)
    int iUnkA8;                     // +0xA8 passed to the client on connect
    int iUnkAC;                     // +0xAC request timeout passed to the client
    int iUnkB0;                     // +0xB0
    int iUnkB4;                     // +0xB4 set once a text send passed a callback
    int iStatusArg;                 // +0xB8 (0 = plain copy of the status text)
    int iDoneCode;                  // +0xBC deferred completion for pFindCb (9), sent by BuddyApiFlush
    int iDoneArg;                   // +0xC0
    void *pEntries;                 // +0xC4 list of entries (a LobbyListT)
} BuddyApiT;                        // 0xC8 bytes


// ea-w02
const char *BuddyRosterName(BuddyEntryT *pEntry);                       // 0x211310
const char *BuddyGetPresence(BuddyEntryT *pEntry);                      // 0x211380
void BuddyApiSetSort(BuddyApiT *pApi, void *pSort);                     // 0x211680
int BuddyRosterHasMessage(BuddyEntryT *pEntry);                         // 0x211460
const char *BuddyApiNameAt(BuddyApiT *pApi, int iIndex);                // 0x211270
int BuddyRosterMsgCount(BuddyEntryT *pEntry);                           // 0x2114A0
void BuddyApiLogin(BuddyApiT *pApi, const char *pPass, const char *pLocale); // 0x2116D0
int BuddyRosterFlag(BuddyEntryT *pEntry);                               // 0x211320
int BuddyRosterIsInvited(BuddyEntryT *pEntry);                          // 0x211340
int BuddyRosterIsBlocked(BuddyEntryT *pEntry);                          // 0x211360
int BuddyRosterIsPending(BuddyEntryT *pEntry);                          // 0x211390
int BuddyRosterIsJoinable(BuddyEntryT *pEntry);                         // 0x2113D0
int BuddyRosterKind(BuddyEntryT *pEntry);                               // 0x211440
int BuddyRosterState(BuddyEntryT *pEntry);                              // 0x2113B0
int BuddyApiRosterCount(BuddyApiT *pApi);                               // 0x2115F0

// ea-w03
void BuddyApiSetUnk10(BuddyApiT *pApi, int iValue);                     // 0x210E50 (0 stores -1)
int BuddyApiRemove(BuddyApiT *pApi, const char *pName);                 // 0x2120A0
int BuddyApiSetStateCallback(BuddyApiT *pApi, BuddyApiCallbackT pCb, void *pUser); // 0x211250
void BuddyApiDisconnect(BuddyApiT *pApi);                               // 0x211BC0
void BuddyApiNotifyReady(BuddyApiT *pApi);                              // 0x210E70 (placeholder: event 5 to the event callback)
int BuddyApiUninvite(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser); // 0x211D70
// ea4a
int BuddyRosterCompare(int iCtxA, int iCtxB, BuddyRecT *pA, BuddyRecT *pB);                  // 0x211B40
int BuddyApiLookup(BuddyApiT *pApi, const char *pName, int iArg, BuddyApiCallbackT pCb, void *pUser); // 0x211E70
unsigned int BuddyRosterClearFlags(BuddyEntryT *pEntry);               // 0x2117A0 (game header: BuddyRosterGetFlags; returns the masked flags)
void BuddyApiSetDebug(BuddyApiT *pApi, int iLevel, void *pCb);          // 0x2111F0
int BuddyApiSetMsgCallback(BuddyApiT *pApi, BuddyApiCallbackT pCb, void *pUser);   // 0x211280
int BuddyApiSetEventCallback(BuddyApiT *pApi, BuddyApiCallbackT pCb, void *pUser); // 0x2112B0
int BuddyApiSetRosterCallback(BuddyApiT *pApi, BuddyRosterCallbackT pCb, void *pUser); // 0x2112E0
void *BuddyRosterGetMsg(BuddyEntryT *pEntry, int iIndex, int iPeek);    // 0x211470
void BuddyRosterFree(BuddyEntryT *pEntry);                              // 0x2117D0
int BuddyApiSetProduct(BuddyApiT *pApi, const char *pTitle, int iSku, const char *pLocale); // 0x211220
BuddyEntryT *BuddyApiGetRoster(BuddyApiT *pApi, int iIndex);            // 0x2115C0

// ea-w04
BuddyEntryT *BuddyApiFind(BuddyApiT *pApi, const char *pName);          // 0x211580
int BuddyApiInvite(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser); // 0x212A50
int BuddyApiUpdate(BuddyApiT *pApi);                                    // 0x211690
const char *BuddyApiFindEx(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser); // 0x211920
void BuddyApiDestroy(BuddyApiT *pApi);                                  // 0x211BE0
BuddyApiT *BuddyApiCreate(const char *pProduct, const char *pVersion);  // 0x212F60
int BuddyApiSetPresence(BuddyApiT *pApi, int iPresence);                // 0x211750
int BuddyRosterIsInGame(BuddyEntryT *pEntry);                           // 0x211C80
int BuddyApiProbeAll(BuddyApiT *pApi);                                  // 0x2125A0 (placeholder: sends the four 1/0 combinations)
void BuddyRosterStatusText(BuddyEntryT *pEntry, char *pOut);            // 0x2113F0
int BuddyApiConnect(BuddyApiT *pApi, int iAddr, int iPort, const char *pUser, const char *pPath); // 0x212FB0
void BuddyApiHandleMsg(void *pUnused, BuddyMsgT *pMsg, BuddyApiT *pApi); // 0x212E10 (placeholder; message callback shape (a, msg, user))
void BuddyRosterFreeMsg(BuddyEntryT *pEntry, int iIndex);               // 0x2114B0
void BuddyApiFreeEntries(BuddyApiT *pApi);                              // 0x210EA0

// ea-w05
int BuddyApiEventCode(int iCmd);                                        // 0x210DE0 (4cc -> event number)
int BuddyApiCanRequest(BuddyApiT *pApi, int iFlags);                    // 0x2123D0
int BuddyApiCountFlag(BuddyApiT *pApi, unsigned int uMask);             // 0x211AD0
int BuddyApiSetFlags(BuddyApiT *pApi, const char *pName, unsigned int uMask); // 0x211610 (clears mark bits)
void BuddyApiAdd(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser); // 0x211C20
int BuddyApiNamedRequest(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser); // 0x2129F0
BuddyEntryT *BuddyApiMakeEntry(BuddyApiT *pApi, BuddyRecT *pRec);       // 0x211020
int BuddyApiPresence(BuddyApiT *pApi, int iState, int iPresence, int iArg, int iDelay); // 0x2116E0
void BuddyApiRemoveAll(BuddyApiT *pApi);                                // 0x212A90
void BuddyRosterSetMark(BuddyEntryT *pEntry, int iMark);                // 0x211500
void BuddyApiReset(BuddyApiT *pApi);                                    // 0x211800

// ea11e (the rest of the module; 0x210F00 is a static of buddyapi.cpp)
void BuddyApiAddCb(void *pClient, BuddyMsgT *pMsg, BuddyApiT *pApi);    // 0x210F50 request reply callback
BuddyEntryT *BuddyApiApply(BuddyApiT *pApi, BuddyRecT tOld, BuddyRecT tNew); // 0x211090
int BuddyRosterOldestMsg(BuddyEntryT *pEntry, int bReadOnly, unsigned int *pTime); // 0x211150
void BuddyApiRosterCb(void *pClient, int iUnused, BuddyApiT *pApi);     // 0x211880 roster loaded
int BuddyApiRequest(BuddyApiT *pApi, const char *pName, int iFlags, BuddyApiCallbackT pCb, void *pUser); // 0x211960
int BuddyRosterSend(BuddyEntryT *pEntry, BuddyApiCallbackT pCb, void *pUser); // 0x211CD0
int BuddyApiBlock(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser); // 0x211DA0
int BuddyApiRespond(BuddyApiT *pApi, const char *pName, int iAnswer, BuddyApiCallbackT pCb, void *pUser); // 0x211EF0
int BuddyApiSendAction(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser); // 0x211FC0
int BuddyApiSendText(BuddyApiT *pApi, const char *pName, const char *pText, BuddyApiCallbackT pCb, void *pUser); // 0x2120C0
int BuddyApiProbeLimit(BuddyApiT *pApi);                                // 0x212320
int BuddyApiDropOldest(BuddyApiT *pApi, int bInGameOnly, int bReadOnly); // 0x212450
int BuddyApiRequestEx(BuddyApiT *pApi, const char *pName, int iFlags, int iArg, BuddyApiCallbackT pCb, void *pUser); // 0x2125F0
void BuddyApiRosterEventCb(void *pClient, BuddyRecT *pRec, int iKind, int iWhat, BuddyApiT *pApi); // 0x2127F0
void BuddyApiFlush(BuddyApiT *pApi);                                    // 0x212910
void BuddyApiConnectCb(void *pClient, BuddyMsgT *pMsg, BuddyApiT *pApi); // 0x212B00
void BuddyApiChatDispatch(BuddyApiT *pApi, const char *pUser, BuddyMsgT *pMsg); // 0x212C60
BuddyApiT *BuddyApiInit(BuddyApiT *pApi, const char *pProduct, const char *pVersion); // 0x212E60

#ifdef __cplusplus
}
#endif

#endif
