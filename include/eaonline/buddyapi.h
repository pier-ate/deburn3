// EA online SDK: BuddyApi, the public layer of the buddy (messenger/presence) client (0x210DE0-0x213000).
// The game's view of the API is
// include/cg1/buddyclient.h (opaque BuddyApiRefT / BuddyRosterT); this is the library's own layout.
#ifndef EAONLINE_BUDDYAPI_H
#define EAONLINE_BUDDYAPI_H

#ifdef __cplusplus
extern "C" {
#endif

// the bits of BuddyRecT::uFlags that say what the user is to us; a request sets or clears one of them (iFlags).
// The meanings come from the game's own texts for them: its menu for a user (0x95510: "REVOKE FRIEND REQUEST", "ADD AS
// FRIEND", ..) and the prompts of the actions (0x942B0 "Blocking messages..", 0x944B0, 0x94690).
enum
{
    BUDDY_FRIEND = 0x4,             // on the server's list B (at most iMaxFriends)
    BUDDY_MUTED = 0x200,            // on the server's list I: its messages are blocked (at most iMaxMuted)
    BUDDY_ASKED_US = 0x40000,       // its friend request waits for our answer
    BUDDY_ASKED = 0x80000,          // our friend request waits for its answer
    BUDDY_TEMP = 0x100000,          // only in this roster, on no list (at most iMaxTemp)
    BUDDY_PADD = 0x800000,          // goes with BUDDY_TEMP: the client sends 'PADD' when it is set, 'PDEL' when cleared
    BUDDY_NO_REPLY = 0x2000000      // a chat message from it had NOREPLY=1: 0x2120C0, 0x2129F0 and 0x211DA0 return -2
};

// more bits of BuddyRecT::uFlags: the game invite between the user and the buddy, also the change code of a
// 'ginv' event. The client (BuddyClientApplyFlags 0x21DA70) makes four of them from the Xbox friend flags named here.
enum
{
    BUDDY_GAME_ACCEPTED = 0x8,      // XONLINE_FRIENDSTATE_FLAG_INVITEACCEPTED
    BUDDY_GAME_REJECTED = 0x400,    // XONLINE_FRIENDSTATE_FLAG_INVITEREJECTED
    BUDDY_GAME_OVER = 0x800,        // none of the four Xbox flags is set any more
    BUDDY_GAME_READY = 0x8000,      // the presence of the awaited user has come (0x21D550)
    BUDDY_GAME_SENT = 0x20000,      // XONLINE_FRIENDSTATE_FLAG_SENTINVITE
    BUDDY_GAME_RECEIVED = 0x400000, // XONLINE_FRIENDSTATE_FLAG_RECEIVEDINVITE
    BUDDY_GAME_TIMEOUT = 0x4000000, // accepted 600 seconds ago, and the user has not come (BuddyApiFlush)
    BUDDY_GAME_BITS = BUDDY_GAME_ACCEPTED | BUDDY_GAME_REJECTED | BUDDY_GAME_OVER | BUDDY_GAME_READY | BUDDY_GAME_SENT
                      | BUDDY_GAME_RECEIVED | BUDDY_GAME_TIMEOUT
};

// BuddyApiT::iState, set by BuddyApiConnectCb, which reads it off the client's state and the answer to the login. The game's
// names for the same values are BUDDYCONN_.. (EBuddyConnection, include/cg1/buddyclient.h)
enum
{
    BUDDYAPISTATE_OFFLINE = 0,          // never connected, disconnected, or the connection was lost
    BUDDYAPISTATE_CONNECTING = 1,
    BUDDYAPISTATE_ONLINE = 2,           // logged in
    BUDDYAPISTATE_NOT_AUTHORISED = 3,   // the login was refused with 'auth'
    BUDDYAPISTATE_USER_NAME = 4,        // .. with 'user'
    BUDDYAPISTATE_NETWORK = 5,          // no such host, no connection, or the login was refused with 'netw'
    BUDDYAPISTATE_ERROR = 6,            // anything else
    BUDDYAPISTATE_TIMEOUT = 7
};

enum { BUDDYMSG_NO_ERROR = 0 };         // BuddyMsgT::iCode when all is well

// a buddy to be added with BUDDY_TEMP as soon as the connection is up (the elements of BuddyApiT::pWaiting)
typedef struct BuddyWaitT
{
    char aName[0x24];               // +0x00 (0x21 bytes are copied)
    int iMarks;                     // +0x24 for BuddyEntryT::usMark
} BuddyWaitT;                       // 0x28 bytes

// Record of one buddy (the roster entry's payload); a name string starts it.
// Must have an 8-byte member: the functions with a BuddyRecT local (0x211960 / 0x211DA0 / 0x2125F0, 0x21D550 /
// 0x21E6E0 / 0x21E8C0) align it to 8. It shares +0x100 with pEntry, because BuddyClientParsePresence 0x21CCF0 uses the
// rest. `__declspec(align(8))` does not compile here: BuddyRecT is passed by value.
typedef struct BuddyRecT
{
    char aName[0x21];               // +0x00 user name
    char aLang[0x14];               // +0x21 language name (BuddyLangFind)
    char aStatus[0x50];             // +0x35 the PROD field of the presence (product status text)
    char aPresence[0x29];           // +0x85 TITL: the title being played (0x211380; "Server Missing Title")
    char aExtra[0x40];              // +0xAE EXTR (only with a PROD field: flag 0x2000)
    char aUnkEE[2];
    int iPresence;                       // +0xF0 STAT EX value: the user's presence number (0x211460 reads it)
    char aLangCode[3];              // +0xF4 the two-letter language code of the status text, NUL
    signed char cState;             // +0xF7 SHOW index (s_apShow: DISC CHAT AWAY XA DND PASS)
    unsigned int uFlags;            // +0xF8 the BUDDY_.. and BUDDY_GAME_.. bits above; bit 12 (0x1000) = can be joined (ATTR
                                    // J), 13 (0x2000) = plays this game (PROD), 16 = request iRequestId is not answered yet
    int iRequestId;                     // +0xFC the client's request that adds the user
    union
    {
        struct BuddyEntryT *pEntry; // +0x100 the roster entry that wraps this record
        __int64 iAlign;             // (only makes the record 8-aligned; see above)
    };
} BuddyRecT;                        // 0x108 bytes (8-aligned; the client copies 0x108)

struct BuddyApiT;

// A buddy in the roster, with the messages from it, read or not.
typedef struct BuddyEntryT
{
    BuddyRecT *pRec;                // +0x00
    unsigned short usNewMsg;        // +0x04 set to 1 when a chat message is queued (0x212C60)
    unsigned short usUnk06;
    unsigned short usUnk08;
    unsigned short usMark;          // +0x0A why a BUDDY_TEMP user is here: 1 a message came (0x211610 clears the bits)
    void *pMsgs;                   // +0x0C message list (a LobbyListT; count through the shared list getter 0x1B35F0)
    struct BuddyApiT *pOwner;       // +0x10
} BuddyEntryT;

// Callbacks: msg/event/state/roster handlers take the API first and the user value last.
typedef void (*BuddyApiCallbackT)(struct BuddyApiT *pApi, int iA, int iB, void *pUser);
// Roster change handler (+0x58): the entry and the BUDDY_GAME_* bit that has come (1 = he is ready, found at a roster reload).
typedef void (*BuddyRosterCallbackT)(struct BuddyApiT *pApi, BuddyEntryT *pEntry, int iWhat, void *pUser);

// A client message / request reply (0x18 bytes; queued copies live in BuddyEntryT::pMsgs).
typedef struct BuddyMsgT
{
    int iType;                      // +0x00 four-character code ('chat', 'addu', 'auth', 'conn', ...)
    int iArg04;                     // +0x04 'conn': the client's state, BUDDYCLIENTSTATE_.. (buddyclient.h)
    int iCode;                      // +0x08 result / reason ('full' -> -5; 'auth': 0, 'auth', 'user', 'netw', ...)
    unsigned int uTime;             // +0x0C receive time (0x211150 picks the oldest)
    unsigned int uFlags;            // +0x10 bit 0 read
    const char *pText;              // +0x14 tagged record
} BuddyMsgT;

// The API's state: the connection, the roster, the game's callbacks and the limits (fixed in BuddyApiInit).
typedef struct BuddyApiT
{
    void *(*pAlloc)(int iSize);     // +0x00 allocator (DirtyMemAlloc 0x1B9070)
    void (*pFree)(void *pMem);      // +0x04 releases an allocation (DirtyMemFree 0x1B9050)
    struct BuddyClientT *pClient;   // +0x08 buddy protocol client (include/eaonline/buddyclient.h)
    int iUnk0C;
    int iLastResult;                // +0x10 of the last request; -1 = it still runs, -109 = there was none
    int iShow;                      // +0x14 own presence, an index of s_apShow (1 CHAT, 5 PASS)
    void *pRoster;                  // +0x18 roster list (a LobbyListT)
    void *pMsgUser;                 // +0x1C
    BuddyApiCallbackT pMsgCb;       // +0x20
    void *pEventUser;               // +0x24
    BuddyApiCallbackT pEventCb;     // +0x28
    void *pFindUser;                // +0x2C (set by 0x211920)
    BuddyApiCallbackT pFindCb;      // +0x30
    void *pStateUser;               // +0x34
    BuddyApiCallbackT pStateCb;     // +0x38
    int iState;                     // +0x3C BUDDYAPISTATE_..
    int bRosterChanged;             // +0x40
    void *pSort;                    // +0x44 roster sort callback
    void *pDebugCb;                 // +0x48
    int iUnk4C;
    int iMsgTotal;                  // +0x50 queued messages over all entries
    unsigned int uTick;             // +0x54 client clock from the last BuddyApiFlush (0x21F630)
    BuddyRosterCallbackT pRosterCb; // +0x58
    void *pRosterUser;              // +0x5C
    BuddyRosterCallbackT pPgetCb;   // +0x60 'pget' handler (0x2127F0)
    void *pPgetUser;                // +0x64
    unsigned int uInviteTime;       // +0x68 by when the friend who accepted our game invite must come (0 = nobody awaited)
    char aInviteName[0x20];         // +0x6C his name
    int iInviteArg;                 // +0x8C passed to the client's game-invite requests
    int iMaxFriends;                // +0x90 most users with BUDDY_FRIEND
    int iMaxTemp;                   // +0x94 with BUDDY_TEMP
    int iMaxMuted;                  // +0x98 with BUDDY_MUTED
    int iMsgLimit;                  // +0x9C queued-message limit (100)
    int iUnkA0;
    int iTextMax;                   // +0xA4 longest chat text (200)
    int iConnectTimeout;            // +0xA8 passed to the client on connect
    int iRequestTimeout;            // +0xAC request timeout passed to the client
    int bHoldPresence;              // +0xB0 do not send the presence (never set)
    int bTextReply;                 // +0xB4 set once a text send passed a callback
    int iStatusArg;                 // +0xB8 character table for the status text (BuddyCharRangeT *; 0 = plain copy)
    int iDoneCode;                  // +0xBC deferred completion for pFindCb (9), sent by BuddyApiFlush
    int iDoneArg;                   // +0xC0
    void *pWaiting;                 // +0xC4 the BuddyWaitT records still to be added (a LobbyListT)
} BuddyApiT;                        // 0xC8 bytes


const char *BuddyRosterName(BuddyEntryT *pEntry);                       // 0x211310
const char *BuddyGetPresence(BuddyEntryT *pEntry);                      // 0x211380
void BuddyApiSetSort(BuddyApiT *pApi, void *pSort);                     // 0x211680
int BuddyRosterPresence(BuddyEntryT *pEntry);                         // 0x211460 (the user's presence number)
const char *BuddyApiNameAt(BuddyApiT *pApi, int iIndex);                // 0x211270 (a result of BuddyApiFindUser)
int BuddyRosterMsgCount(BuddyEntryT *pEntry);                           // 0x2114A0
void BuddyApiPresenceDiff(BuddyApiT *pApi, const char *pText, const char *pLanguage); // 0x2116D0 (sets a status text)
int BuddyRosterIsMuted(BuddyEntryT *pEntry);                               // 0x211320
int BuddyRosterAskedUs(BuddyEntryT *pEntry);                          // 0x211340
int BuddyRosterIsAsked(BuddyEntryT *pEntry);                          // 0x211360
int BuddyRosterIsFriend(BuddyEntryT *pEntry);                          // 0x211390
int BuddyRosterIsSameProduct(BuddyEntryT *pEntry);                         // 0x2113D0 (plays this game)
int BuddyRosterIsNoReply(BuddyEntryT *pEntry);                               // 0x211440 (1 = no reply wanted)
int BuddyRosterState(BuddyEntryT *pEntry);                              // 0x2113B0 (0 offline)
int BuddyApiRosterCount(BuddyApiT *pApi);                               // 0x2115F0

void BuddyApiSetLastOpState(BuddyApiT *pApi, int iValue);                     // 0x210E50 (0 stores -1)
int BuddyApiRemove(BuddyApiT *pApi, const char *pName);                 // 0x2120A0
int BuddyApiSetStateCallback(BuddyApiT *pApi, BuddyApiCallbackT pCb, void *pUser); // 0x211250
void BuddyApiDisconnect(BuddyApiT *pApi);                               // 0x211BC0
void BuddyApiSignalListChanged(BuddyApiT *pApi);                              // 0x210E70 (event 5 to the event callback)
int BuddyApiUnmute(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser); // 0x211D70
int BuddyRosterCompare(int iCtxA, int iCtxB, BuddyRecT *pA, BuddyRecT *pB);                  // 0x211B40
int BuddyApiAnswerFriend(BuddyApiT *pApi, const char *pName, int iAnswer, BuddyApiCallbackT pCb, void *pUser); // 0x211E70
unsigned int BuddyRosterGetFlags(BuddyEntryT *pEntry);               // 0x2117A0 (the BUDDY_GAME_* bits)
void BuddyApiSetDebug(BuddyApiT *pApi, int iLevel, void *pCb);          // 0x2111F0
int BuddyApiSetMsgCallback(BuddyApiT *pApi, BuddyApiCallbackT pCb, void *pUser);   // 0x211280
int BuddyApiSetEventCallback(BuddyApiT *pApi, BuddyApiCallbackT pCb, void *pUser); // 0x2112B0
int BuddyApiSetRosterCallback(BuddyApiT *pApi, BuddyRosterCallbackT pCb, void *pUser); // 0x2112E0
void *BuddyRosterGetMsg(BuddyEntryT *pEntry, int iIndex, int bMarkRead); // 0x211470
void BuddyRosterFree(BuddyEntryT *pEntry);                              // 0x2117D0
int BuddyApiSetProduct(BuddyApiT *pApi, const char *pTitle, int iSku, const char *pLanguages); // 0x211220
BuddyEntryT *BuddyApiGetRoster(BuddyApiT *pApi, int iIndex);            // 0x2115C0

BuddyEntryT *BuddyApiFind(BuddyApiT *pApi, const char *pName);          // 0x211580
int BuddyApiRemoveFriend(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser); // 0x212A50
int BuddyApiUpdate(BuddyApiT *pApi);                                    // 0x211690
const char *BuddyApiFindSetCallback(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser); // 0x211920
void BuddyApiDestroy(BuddyApiT *pApi);                                  // 0x211BE0
BuddyApiT *BuddyApiCreate(const char *pProduct, const char *pVersion);  // 0x212F60
int BuddyApiSetPresence(BuddyApiT *pApi, int iPresence);                // 0x211750
int BuddyRosterIsTemp(BuddyEntryT *pEntry);                           // 0x211C80
int BuddyApiJettisonOldMsg(BuddyApiT *pApi);                                  // 0x2125A0 (frees one queued message)
void BuddyRosterStatusText(BuddyEntryT *pEntry, char *pOut);            // 0x2113F0
int BuddyApiConnect(BuddyApiT *pApi, int iAddr, int iPort, const char *pUser, const char *pPath); // 0x212FB0 (iAddr = the host name, a pointer)
void BuddyApiHandleMsg(void *pUnused, BuddyMsgT *pMsg, BuddyApiT *pApi); // 0x212E10 (a message callback)
void BuddyRosterFreeMsg(BuddyEntryT *pEntry, int iIndex);               // 0x2114B0
void BuddyApiFreeEntries(BuddyApiT *pApi);                              // 0x210EA0

int BuddyApiEventCode(int iCmd);                                        // 0x210DE0 (4cc -> event number)
int BuddyApiCanRequest(BuddyApiT *pApi, int iFlags);                    // 0x2123D0
int BuddyApiCountFlag(BuddyApiT *pApi, unsigned int uMask);             // 0x211AD0
int BuddyApiClearMarks(BuddyApiT *pApi, const char *pName, unsigned int uMask); // 0x211610 (clears mark bits)
void BuddyApiFindUser(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser); // 0x211C20
int BuddyApiMute(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser); // 0x2129F0
BuddyEntryT *BuddyApiMakeEntry(BuddyApiT *pApi, BuddyRecT *pRec);       // 0x211020
int BuddyApiPresence(BuddyApiT *pApi, int iState, int iPresence, int iArg, int iDelay); // 0x2116E0
void BuddyApiAddWaiting(BuddyApiT *pApi);                                // 0x212A90
void BuddyRosterFreeMsgs(BuddyEntryT *pEntry, int bReadOnly);            // 0x211500 (frees the entry's messages: 0 all, else the read ones)
void BuddyApiReset(BuddyApiT *pApi);                                    // 0x211800

void BuddyApiAddCb(void *pClient, BuddyMsgT *pMsg, BuddyApiT *pApi);    // 0x210F50 request reply callback
BuddyEntryT *BuddyApiApply(BuddyApiT *pApi, BuddyRecT tOld, BuddyRecT tNew); // 0x211090
int BuddyRosterOldestMsg(BuddyEntryT *pEntry, int bReadOnly, unsigned int *pTime); // 0x211150
void BuddyApiRosterCb(void *pClient, int iUnused, BuddyApiT *pApi);     // 0x211880 roster loaded
int BuddyApiDropFlag(BuddyApiT *pApi, const char *pName, int iFlags, BuddyApiCallbackT pCb, void *pUser); // 0x211960
int BuddyRosterJoinGame(BuddyEntryT *pEntry, BuddyApiCallbackT pCb, void *pUser); // 0x211CD0
int BuddyApiAskFriend(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser); // 0x211DA0
int BuddyApiRespond(BuddyApiT *pApi, const char *pName, int iAnswer, BuddyApiCallbackT pCb, void *pUser); // 0x211EF0
int BuddyApiInviteToGame(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser); // 0x211FC0
int BuddyApiSendText(BuddyApiT *pApi, const char *pName, const char *pText, BuddyApiCallbackT pCb, void *pUser); // 0x2120C0
int BuddyApiRemoveFirstTemp(BuddyApiT *pApi);                                // 0x212320
int BuddyApiDropOldest(BuddyApiT *pApi, int bTempOnly, int bReadOnly); // 0x212450
int BuddyApiAddFlag(BuddyApiT *pApi, const char *pName, int iFlags, int iMarks, BuddyApiCallbackT pCb, void *pUser); // 0x2125F0
void BuddyApiRosterEventCb(void *pClient, BuddyRecT *pRec, int iKind, int iWhat, BuddyApiT *pApi); // 0x2127F0
void BuddyApiFlush(BuddyApiT *pApi);                                    // 0x212910
void BuddyApiConnectCb(void *pClient, BuddyMsgT *pMsg, BuddyApiT *pApi); // 0x212B00
void BuddyApiChatDispatch(BuddyApiT *pApi, const char *pUser, BuddyMsgT *pMsg); // 0x212C60
BuddyApiT *BuddyApiInit(BuddyApiT *pApi, const char *pProduct, const char *pVersion); // 0x212E60

#ifdef __cplusplus
}
#endif

#endif
