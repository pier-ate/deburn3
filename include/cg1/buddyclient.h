// The buddy client: friends, their presence, messages and invitations (src/cg1/online/lobbyclient.cpp and
// online/buddyclient.cpp). The game's instance is at 0x57C1CC, right after the lobby client (0x57BCFC, 0x4D0 bytes) in the net
// session. It wraps EA's buddy API (src/eaonline/buddyapi.cpp, plain cdecl; include/eaonline/buddyapi.h has the library's own
// view of the types and the flag names).
#ifndef CG1_BUDDYCLIENT_H
#define CG1_BUDDYCLIENT_H

#include "eaonline/sharedvalues.h"      // BUDDYANSWER_

struct BuddyApiRefT;
struct BuddyRosterT;
// A message from the buddy server.
struct BuddyMsgT
{
    int         m_type;                 // +0x00 four-character code ('admn', ...)
    char        m_pad04[0x10];
    const char *m_text;                 // +0x14 tagged "KEY=value" record
};

typedef void (*BuddyStateCallbackT)(BuddyApiRefT *ref, int unused, int event, void *user);
typedef void (*BuddyMsgCallbackT)(BuddyApiRefT *ref, BuddyMsgT *msg, void *user);
typedef void (*BuddyEventCallbackT)(BuddyApiRefT *ref, int a, int b, void *user);
typedef void (*BuddyRosterCallbackT)();
typedef int  (*BuddySortT)(BuddyApiRefT *ref, void *user, const char *a, const char *b);

// Completion callbacks the game passes to the buddy requests.
typedef void (*BuddyDoneT)(bool ok, void *user);
typedef void (*BuddyErrorT)(bool ok, int unused, int error, void *user);

extern "C" {
BuddyApiRefT *BuddyApiCreate(const char *product, const char *version);                      // 0x212F60
void BuddyApiSetDebug(BuddyApiRefT *ref, int level, void (*callback)());                       // 0x2111F0
// The four setters return 0, -3 (no api) or -5 (a handler is already set).
int  BuddyApiSetStateCallback(BuddyApiRefT *ref, BuddyStateCallbackT callback, void *user);    // 0x211250
int  BuddyApiSetMsgCallback(BuddyApiRefT *ref, BuddyMsgCallbackT callback, void *user);        // 0x211280
int  BuddyApiSetEventCallback(BuddyApiRefT *ref, BuddyEventCallbackT callback, void *user);    // 0x2112B0
int  BuddyApiSetRosterCallback(BuddyApiRefT *ref, void (*callback)(), void *user);             // 0x2112E0
void BuddyApiSetSort(BuddyApiRefT *ref, BuddySortT compare);                                   // 0x211680
void BuddyApiDisconnect(BuddyApiRefT *ref);                                                    // 0x211BC0
void BuddyApiFlush(BuddyApiRefT *ref);                                                         // 0x212910
void BuddyApiDestroy(BuddyApiRefT *ref);                                                       // 0x211BE0
void BuddyApiSetProduct(BuddyApiRefT *ref, const char *title, int sku, const char *locale);    // 0x211220
int  BuddyApiConnect(BuddyApiRefT *ref, int addr, int port, const char *user, const char *path); // 0x212FB0
BuddyRosterT *BuddyApiFind(BuddyApiRefT *ref, const char *name);                               // 0x211580 by name
const char *BuddyApiNameAt(BuddyApiRefT *ref, int index);                                       // 0x211270 a user that BuddyApiFindUser found, not one of the roster (0 past the end)
BuddyRosterT *BuddyApiGetRoster(BuddyApiRefT *ref, int index);                                 // 0x2115C0 by index (0 past the end)
int  BuddyApiRosterCount(BuddyApiRefT *ref);                                                    // 0x2115F0
const char *BuddyRosterName(BuddyRosterT *entry);                                              // 0x211310
const char *BuddyGetPresence(BuddyRosterT *entry);                                             // 0x211380
int  BuddyRosterState(BuddyRosterT *entry);                                                    // 0x2113B0
int  BuddyRosterIsSameProduct(BuddyRosterT *entry);                                            // 0x2113D0 plays this game
int  BuddyRosterIsNoReply(BuddyRosterT *entry);                                                     // 0x211440 a message from him said that he takes no answer (BUDDY_NO_REPLY)
int  BuddyRosterIsMuted(BuddyRosterT *entry);                                                     // 0x211320
void BuddyRosterStatusText(BuddyRosterT *entry, char *out);                                    // 0x2113F0
void BuddyApiPresenceDiff(BuddyApiRefT *ref, const char *text, const char *language);           // 0x2116D0 (a status text)
void BuddyApiPresence(BuddyApiRefT *ref, int state, int info, void *user, int flags);          // 0x2116E0

const char *TagFieldFind(const char *record, const char *tag);                                 // 0x2134B0
int  TagFieldGetNumber(const char *field, int defval);                                         // 0x213DA0
int  TagFieldGetString(const char *field, char *buf, int size, const char *defval);            // 0x214040

// online/buddyclient's requests and roster queries; each request completes through its callback.
typedef void (*BuddyRequestCallbackT)(BuddyApiRefT *ref, int event, int error, void *user);
int  BuddyApiMute(BuddyApiRefT *ref, const char *name, BuddyRequestCallbackT cb, void *user);  // 0x2129F0
int  BuddyApiSendText(BuddyApiRefT *ref, const char *name, const char *text, BuddyRequestCallbackT cb, void *user); // 0x2120C0
void BuddyRosterFreeMsgs(BuddyRosterT *entry, int readOnly);                                    // 0x211500
int  BuddyApiFindUser(BuddyApiRefT *ref, const char *name, BuddyRequestCallbackT cb, void *user);    // 0x211C20
int  BuddyApiAskFriend(BuddyApiRefT *ref, const char *name, BuddyRequestCallbackT cb, void *user);  // 0x211DA0
int  BuddyApiInviteToGame(BuddyApiRefT *ref, const char *name, BuddyRequestCallbackT cb, void *user); // 0x211FC0
int  BuddyApiAnswerFriend(BuddyApiRefT *ref, const char *name, int mode, BuddyRequestCallbackT cb, void *user); // 0x211E70 (called by the online friends screen)
int  BuddyApiRespond(BuddyApiRefT *ref, const char *name, int answer, BuddyRequestCallbackT cb,
                     void *user);                                                              // 0x211EF0
int  BuddyApiRemoveFriend(BuddyApiRefT *ref, const char *name, BuddyRequestCallbackT cb, void *user); // 0x212A50
int  BuddyApiUnmute(BuddyApiRefT *ref, const char *name, BuddyRequestCallbackT cb, void *user); // 0x211D70
void BuddyApiClearMarks(BuddyApiRefT *ref, const char *name, int flags);                         // 0x211610
int  BuddyApiRemove(BuddyApiRefT *ref, const char *name);                                       // 0x2120A0
int  BuddyRosterJoinGame(BuddyRosterT *entry, int a, int b);                                        // 0x211CD0
// A message that a friend has sent, such as an invitation to a game.
struct BuddyRosterMsgT { char m_pad[0x14]; const char *m_text; };
BuddyRosterMsgT *BuddyRosterGetMsg(BuddyRosterT *entry, int index, int peek);                  // 0x211470
int  BuddyRosterMsgCount(BuddyRosterT *entry);                                                  // 0x2114A0
void BuddyRosterFreeMsg(BuddyRosterT *entry, int index);                                        // 0x2114B0
int  BuddyRosterAskedUs(BuddyRosterT *entry);                                                 // 0x211340
int  BuddyRosterIsAsked(BuddyRosterT *entry);                                                 // 0x211360
int  BuddyRosterIsFriend(BuddyRosterT *entry);                                                 // 0x211390
int  BuddyRosterIsTemp(BuddyRosterT *entry);                                                  // 0x211C80
unsigned BuddyRosterGetFlags(BuddyRosterT *entry);                                              // 0x2117A0
unsigned NetTimeZoneOffset();                                                                             // 0x21C550
int  TagFieldGetDate(const char *field, int *year, int *month, int *day, int *hour, int *minute,
                     int *second, unsigned now);                                                // 0x214710
}

// Locale names by language (0x3A78F0).
extern const char *const g_buddyLocales[];   // 0x003A78F0

void NullFunction();                                            // 0x20CD0 (src/app/nullfunction.cpp: the shared empty function)
// 0x1BE780 (online/buddyclient): the roster sort (a BuddySortT, installed by CBuddyClient::Create).
int  BuddyCompareEntries(BuddyApiRefT *ref, void *user, const char *a, const char *b);
int  BuddyTranslateError(int code);                             // 0x1BE3A0 (code=EAX; online/buddyclient)

// online/buddyclient's request callbacks (BuddyRequestCallbackT; user = the CBuddyClient). The front end
// passes 0x1BDF00/0x1BDFD0/0x1BE020 to the library itself after filling in the client's slot.
void BuddySendCallback(BuddyApiRefT *ref, int event, int error, void *user);   // 0x1BDF00 (event 7)
void BuddyFindCallback(BuddyApiRefT *ref, int event, int error, void *user);     // 0x1BDF80 (event 6)
void BuddyMuteCallback(BuddyApiRefT *ref, int event, int error, void *user);      // 0x1BDFD0 (events 2, 4)
void BuddyUnmuteCallback(BuddyApiRefT *ref, int event, int error, void *user);      // 0x1BE020 (events 3, 4)
void BuddyRemoveCallback(BuddyApiRefT *ref, int event, int error, void *user);  // 0x1BE1F0 (event 3)
void BuddyAskFriendCallback(BuddyApiRefT *ref, int event, int error, void *user);   // 0x1BE610
void BuddyRespondCallback(BuddyApiRefT *ref, int event, int error, void *user); // 0x1BE740

// How a request to the server ended: the game's own numbers for the errors of EA's library (BuddyTranslateError; the texts:
// FriendsErrorTextId). The numbers without a name have no text of their own.
enum EOnlineError
{
    ONLINEERROR_NONE           = 0,
    ONLINEERROR_USER_NAME      = 2,     // there is no such name
    ONLINEERROR_PARAMETER      = 3,
    ONLINEERROR_NOT_CONNECTED  = 4,
    ONLINEERROR_NOT_FOUND      = 5,     // the player is not in the list of friends
    ONLINEERROR_NO_SLOTS       = 6,     // the game is full
    ONLINEERROR_PASSWORD       = 7,
    ONLINEERROR_NOT_AUTHORISED = 12,
    ONLINEERROR_TIMEOUT        = 13,
    ONLINEERROR_CANCELLED      = 14,
    ONLINEERROR_UNKNOWN        = 17,    // any number of EA's that BuddyTranslateError does not know
    ONLINEERROR_CANNOT_JOIN    = 18     // BuddyRosterJoinGame: he is no friend of ours, or plays another game
};
// The connection to the server of the friends lists as EA's library tells it (BuddyApiRefT::iState, BuddyStateCallback). The
// library's own names for the same numbers are BUDDYAPISTATE_ (eaonline/buddyapi.h).
enum EBuddyConnection
{
    BUDDYCONN_OFFLINE        = 0,
    BUDDYCONN_CONNECTING     = 1,
    BUDDYCONN_ONLINE         = 2,
    BUDDYCONN_NOT_AUTHORISED = 3,
    BUDDYCONN_USER_NAME      = 4,
    BUDDYCONN_NETWORK        = 5,
    BUDDYCONN_ERROR          = 6,
    BUDDYCONN_TIMEOUT        = 7
};

// What a friend is doing (GetBuddyState), and what we tell the friends about ourselves (CBuddyClient::m_state, BuddyApiPresence). 0 to 5
// are the places of the words "DISC", "CHAT", "AWAY", "XA", "DND" and "PASS" in the library's table s_apShow
// (eaonline/buddyclient.cpp). The game itself only ever says OFFLINE, ONLINE and IN_RACE.
enum EBuddyState
{
    BUDDYSTATE_OFFLINE        = 0,
    BUDDYSTATE_ONLINE         = 1,
    BUDDYSTATE_AWAY           = 2,
    BUDDYSTATE_EXTENDED_AWAY  = 3,
    BUDDYSTATE_DO_NOT_DISTURB = 4,
    BUDDYSTATE_IN_RACE        = 5,
    BUDDYSTATE_HIDDEN         = 6,          // only in m_state: the player appears offline, the friends are told OFFLINE
};

// The player's list of friends on EA's server: who is online, invitations, blocked players. There is one (0x57C1CC), from logging
// in to logging out. A request only starts something; the answer comes later through one of the callbacks above.
class CBuddyClient
{
public:
    bool Reset();                                                       // 0x1BD9D0 (this=EAX)
    // What others see us doing: sameGame for players of this game ("Playing <room>"), otherGame, in the language of the locale, for the
    // rest ("Playing Burnout 3: Takedown"). They go out with the next presence.
    void SetStatusTexts(const char *sameGame, const char *otherGame, const char *locale); // 0x1BDA40 (this=ECX, sameGame=EAX; ret 8)
    // 0x1BDA80 (this=ESI; ret 0x10). language is stored as a byte but must stay an int here.
    bool Create(const char *sameGame, const char *otherGame, const char *locale, int language);
    void Destroy();                                                     // 0x1BDB70 (this=ESI)
    int  Connect(const char *account, const char *persona, int addr, int port);  // 0x1BDBD0 (persona=EAX, account=ECX, this=ESI; ret 8)
    int  GetBuddyName(int index, char *out);                           // 0x1BDC90 (this=ECX, index=EAX; ret 4)
    int  GetBuddyState(const char *name, int *out);                    // 0x1BDCD0 (this=ECX, name=EAX, out=ESI)
    int  GetPresenceText(const char *name, char *text);           // expanded into its only caller, 0xBBB90
    int  IsMuted(const char *name, bool *out);                    // 0x1BDD50 (this=ECX, name=EAX, out=ESI)

    // online/buddyclient: requests that complete through a BuddyDoneT, and roster queries. All return
    // a BuddyTranslateError code (5: no such buddy / not allowed).
    int  FindUser(const char *name, BuddyDoneT done, void *user);      // 0x1BDF50 (this=EAX, done=ECX, user=EDX; ret 4)
    int  RemoveFriend(const char *name, BuddyDoneT done, void *user);        // 0x1BE060 (this=ESI, name=EDI, done=EAX, user=ECX)
    int  RemoveBuddy(const char *name, BuddyDoneT done, void *user);   // 0x1BE0F0 (this=ESI, name=EDX, done=EAX, user=ECX)
    int  Unmute(const char *name, BuddyDoneT done, void *user);      // 0x1BE190 (this=ESI, name=EDI, done=EAX, user=ECX)
    int  GetMessage(const char *name, int index, char *text, char *date);  // 0x1BE240 (this=ECX, name=EAX, index=EBX; ret 8)
    int  IsTemp(const char *name, bool *out);                        // 0x1BE320 (this=ECX, name=EAX, out=ESI)
    int  IsFriend(const char *name, bool *out);                       // 0x1BE360 (this=ECX, name=EAX, out=ESI)
    bool HasMessages();                                                // 0x1BE4E0 (this=EDI)
    bool HasFriendRequests();                                                 // 0x1BE530 (this=EDI)
    bool HasGameInvites();                                             // 0x1BE580 (this=EDI)
    int  AskFriend(const char *name, BuddyDoneT done, void *user);         // 0x1BE5E0 (this=EAX, done=ECX, user=EDX; ret 4)
    int  InviteToGame(const char *name, BuddyDoneT done, void *user);    // 0x1BE650 (this=EAX, done=ECX, user=EDX; ret 4)
    int  Accept(const char *name, BuddyDoneT done, void *user);        // 0x1BE680 (this=ESI, name=EBX; ret 8)
    int  Decline(const char *name, BuddyDoneT done, void *user);       // 0x1BE6E0 (this=EAX, done=ECX, user=EDX; ret 4)
    int  CancelInvite(const char *name, BuddyDoneT done, void *user);        // 0x1BE710 (this=EAX, done=ECX, user=EDX; ret 4)

    // online/buddypresence: the text that says what a friend is doing, and whether he plays this game.
    int  GetPresence(const char *name, const char **presence);         // 0x1BE940 (this=ECX, name=EAX)
    int  PlaysSameGame(const char *name, bool *joinable);              // 0x1BE970 (this=ECX, name=EAX)

public:
    char          m_statusSameGame[0x64];   // +0x000 the texts of SetStatusTexts
    char          m_statusOtherGame[0x64];  // +0x064
    char          m_statusLanguage[3];  // +0x0C8 two letters
    bool          m_changed;             // +0x0CB
    bool          m_busy;               // +0x0CC
    int           m_state;              // +0x0D0
    int           m_error;              // +0x0D4 EOnlineError
    // Completion callbacks of the pending buddy requests (online/buddyclient), each with its user value;
    // Reset (lobbyclient.cpp) clears them through the array views.
    BuddyDoneT    m_askDone;          // +0x0D8
    void         *m_askUser;          // +0x0DC
    union {
        int       m_findToMutePairs[6];              // +0x0E0
        struct {
            BuddyDoneT m_findDone;       // +0x0E0
            void      *m_findUser;       // +0x0E4
            BuddyDoneT m_removeDone;    // +0x0E8
            void      *m_removeUser;    // +0x0EC
            BuddyDoneT m_muteDone;        // +0x0F0 events 2 and 4
            void      *m_muteUser;        // +0x0F4
        };
    };
    BuddyDoneT    m_unmuteDone;             // +0x0F8 events 3 and 4 (passed itself as the user value)
    int           m_unmuteUser;
    int           m_unusedPair[2];      // +0x100 a callback and its argument like the others; only cleared
    union {
        int       m_respondPair[2];
        struct {
            BuddyDoneT m_respondDone;   // +0x108
            void      *m_respondUser;   // +0x10C
        };
    };
    union {
        int       m_sendPair[2];             // +0x110
        struct {
            BuddyErrorT m_sendDone;      // +0x110 event 7
            void       *m_sendUser;      // +0x114
        };
    };
    BuddyApiRefT *m_ref;                // +0x118
    int           m_hasHeadset;           // +0x11C
    bool          m_connected;          // +0x120
    bool          m_created;            // +0x121
    char          m_language;           // +0x122
};

#endif
