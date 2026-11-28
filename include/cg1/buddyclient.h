// EA buddy (messenger/presence) client, src/cg1/online/online_007.cpp (config/tu_split.csv tu 539,
// 0x1BD9D0-0x1BDF00) and online_008.cpp. The game's instance is at 0x57C1CC, right after the lobby
// client (0x57BCFC, 0x4D0 bytes) in the net session. It wraps EA's non-LTCG buddy API
// (0x211000-0x213000, plain cdecl); the API names below are placeholders in DirtySDK style.
#ifndef CG1_BUDDYCLIENT_H
#define CG1_BUDDYCLIENT_H

struct BuddyApiRefT;
struct BuddyRosterT;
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
// ea6c: the four setters return int in the library (-3 no api, -5 a handler is already set, 0; include/eaonline/buddyapi.h)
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
const char *BuddyApiNameAt(BuddyApiRefT *ref, int index);                                       // 0x211270 (p410_fron: placeholder name; tail-jumps to 0x21E2D0 with ref+8; 0 past the end)
BuddyRosterT *BuddyApiGetRoster(BuddyApiRefT *ref, int index);                                 // 0x2115C0 by index (0 past the end)
int  BuddyApiRosterCount(BuddyApiRefT *ref);                                                    // 0x2115F0
const char *BuddyRosterName(BuddyRosterT *entry);                                              // 0x211310
int  BuddyRosterState(BuddyRosterT *entry);                                                    // 0x2113B0
int  BuddyRosterKind(BuddyRosterT *entry);                                                     // 0x211440 (p248_fe: placeholder name; 1 = the row's kind the prompt screen tests)
int  BuddyRosterFlag(BuddyRosterT *entry);                                                     // 0x211320
void BuddyRosterStatusText(BuddyRosterT *entry, char *out);                                    // 0x2113F0 (p498_fe: placeholder name; non-LTCG, caller-pop)
void BuddyApiLogin(BuddyApiRefT *ref, const char *password, const char *locale);               // 0x2116D0
void BuddyApiPresence(BuddyApiRefT *ref, int state, int info, void *user, int flags);          // 0x2116E0

const char *TagFieldFind(const char *record, const char *tag);                                 // 0x2134B0
int  TagFieldGetNumber(const char *field, int defval);                                         // 0x213DA0
int  TagFieldGetString(const char *field, char *buf, int size, const char *defval);            // 0x214040

// online_008's requests and roster queries (placeholder names; the request callbacks get
// (ref, user, event, error, this)).
typedef void (*BuddyRequestCallbackT)(BuddyApiRefT *ref, int event, int error, void *user);
int  BuddyApiNamedRequest(BuddyApiRefT *ref, const char *name, BuddyRequestCallbackT cb, void *user);  // 0x2129F0 (p195_fe: placeholder name; completes through `cb`)
int  BuddyApiSendText(BuddyApiRefT *ref, const char *name, const char *text, BuddyRequestCallbackT cb, void *user); // 0x2120C0 (p195_fe: placeholder name)
void BuddyRosterSetMark(BuddyRosterT *entry, int mark);                                        // 0x211500 (p195_fe: placeholder name)
int  BuddyApiAdd(BuddyApiRefT *ref, const char *name, BuddyRequestCallbackT cb, void *user);    // 0x211C20
int  BuddyApiBlock(BuddyApiRefT *ref, const char *name, BuddyRequestCallbackT cb, void *user);  // 0x211DA0
int  BuddyApiSendAction(BuddyApiRefT *ref, const char *name, BuddyRequestCallbackT cb, void *user); // 0x211FC0
int  BuddyApiLookup(BuddyApiRefT *ref, const char *name, int mode, BuddyRequestCallbackT cb, void *user); // 0x211E70 (p60_hot: placeholder name; called by the online friends screen)
int  BuddyApiRespond(BuddyApiRefT *ref, const char *name, int answer, BuddyRequestCallbackT cb,
                     void *user);                                                              // 0x211EF0
int  BuddyApiInvite(BuddyApiRefT *ref, const char *name, BuddyRequestCallbackT cb, void *user); // 0x212A50
int  BuddyApiUninvite(BuddyApiRefT *ref, const char *name, BuddyRequestCallbackT cb, void *user); // 0x211D70
void BuddyApiSetFlags(BuddyApiRefT *ref, const char *name, int flags);                         // 0x211610
int  BuddyApiRemove(BuddyApiRefT *ref, const char *name);                                       // 0x2120A0
int  BuddyRosterSend(BuddyRosterT *entry, int a, int b);                                        // 0x211CD0
struct BuddyRosterMsgT { char m_pad[0x14]; const char *m_text; };
BuddyRosterMsgT *BuddyRosterGetMsg(BuddyRosterT *entry, int index, int peek);                  // 0x211470
int  BuddyRosterMsgCount(BuddyRosterT *entry);                                                  // 0x2114A0
void BuddyRosterFreeMsg(BuddyRosterT *entry, int index);                                        // 0x2114B0
int  BuddyRosterIsInvited(BuddyRosterT *entry);                                                 // 0x211340
int  BuddyRosterIsBlocked(BuddyRosterT *entry);                                                 // 0x211360
int  BuddyRosterIsPending(BuddyRosterT *entry);                                                 // 0x211390
int  BuddyRosterIsInGame(BuddyRosterT *entry);                                                  // 0x211C80
unsigned BuddyRosterClearFlags(BuddyRosterT *entry);                                              // 0x2117A0
unsigned NetTime();                                                                             // 0x21C550
int  TagFieldGetDate(const char *field, int *year, int *month, int *day, int *hour, int *minute,
                     int *second, unsigned now);                                                // 0x214710
}

// Locale names by language (0x3A78F0).
extern const char *const g_buddyLocales[];   // 0x003A78F0

void NullFunction();                                            // 0x20CD0 (src/app/app_003.cpp: the shared empty function)
// 0x1BE780 (online_008): the roster sort (a BuddySortT, installed by CBuddyClient::Create).
int  BuddyCompareEntries(BuddyApiRefT *ref, void *user, const char *a, const char *b);
int  BuddyTranslateError(int code);                             // 0x1BE3A0 (code=EAX; online_008)

// online_008's request callbacks (BuddyRequestCallbackT; user = the CBuddyClient). The front end
// passes 0x1BDF00/0x1BDFD0/0x1BE020 to the library itself after filling in the client's slot.
void BuddyErrorCallback(BuddyApiRefT *ref, int event, int error, void *user);   // 0x1BDF00 (event 7)
void BuddyAddCallback(BuddyApiRefT *ref, int event, int error, void *user);     // 0x1BDF80 (event 6)
void BuddyF0Callback(BuddyApiRefT *ref, int event, int error, void *user);      // 0x1BDFD0 (events 2, 4)
void BuddyF8Callback(BuddyApiRefT *ref, int event, int error, void *user);      // 0x1BE020 (events 3, 4)
void BuddyInviteCallback(BuddyApiRefT *ref, int event, int error, void *user);  // 0x1BE1F0 (event 3)
void BuddyBlockCallback(BuddyApiRefT *ref, int event, int error, void *user);   // 0x1BE610
void BuddyRespondCallback(BuddyApiRefT *ref, int event, int error, void *user); // 0x1BE740

enum EBuddyState
{
    BUDDYSTATE_OFFLINE = 0,
    BUDDYSTATE_ONLINE  = 1,
    BUDDYSTATE_6       = 6,
};

class CBuddyClient
{
public:
    bool Reset();                                                       // 0x1BD9D0 (this=EAX)
    void SetLogin(const char *user, const char *password, const char *locale); // 0x1BDA40 (this=ECX, user=EAX; ret 8)
    // 0x1BDA80 (this=ESI; ret 0x10). language is an int (stored as a byte): the caller 0x962C0 pushes
    // g_language's register as is; a char parameter made ours copy it with `xor ecx,ecx; mov cl,al` (esc151).
    bool Create(const char *user, const char *password, const char *locale, int language);
    void Destroy();                                                     // 0x1BDB70 (this=ESI)
    int  Connect(const char *account, const char *persona, int addr, int port);  // 0x1BDBD0 (persona=EAX, account=ECX, this=ESI; ret 8)
    int  GetBuddyName(int index, char *out);                           // 0x1BDC90 (this=ECX, index=EAX; ret 4)
    int  GetBuddyState(const char *name, int *out);                    // 0x1BDCD0 (this=ECX, name=EAX, out=ESI)
    int  GetBuddyFlag(const char *name, bool *out);                    // 0x1BDD50 (this=ECX, name=EAX, out=ESI)

    // online_008: requests that complete through a BuddyDoneT, and roster queries. All return
    // a BuddyTranslateError code (5: no such buddy / not allowed).
    int  AddBuddy(const char *name, BuddyDoneT done, void *user);      // 0x1BDF50 (this=EAX, done=ECX, user=EDX; ret 4)
    int  Invite(const char *name, BuddyDoneT done, void *user);        // 0x1BE060 (this=ESI, name=EDI, done=EAX, user=ECX)
    int  RemoveBuddy(const char *name, BuddyDoneT done, void *user);   // 0x1BE0F0 (this=ESI, name=EDX, done=EAX, user=ECX)
    int  Uninvite(const char *name, BuddyDoneT done, void *user);      // 0x1BE190 (this=ESI, name=EDI, done=EAX, user=ECX)
    int  GetMessage(const char *name, int index, char *text, char *date);  // 0x1BE240 (this=ECX, name=EAX, index=EBX; ret 8)
    int  IsInGame(const char *name, bool *out);                        // 0x1BE320 (this=ECX, name=EAX, out=ESI)
    int  IsPending(const char *name, bool *out);                       // 0x1BE360 (this=ECX, name=EAX, out=ESI)
    bool HasMessages();                                                // 0x1BE4E0 (this=EDI)
    bool HasInvites();                                                 // 0x1BE530 (this=EDI)
    bool HasGameInvites();                                             // 0x1BE580 (this=EDI)
    int  Block(const char *name, BuddyDoneT done, void *user);         // 0x1BE5E0 (this=EAX, done=ECX, user=EDX; ret 4)
    int  SendAction(const char *name, BuddyDoneT done, void *user);    // 0x1BE650 (this=EAX, done=ECX, user=EDX; ret 4)
    int  Accept(const char *name, BuddyDoneT done, void *user);        // 0x1BE680 (this=ESI, name=EBX; ret 8)
    int  Decline(const char *name, BuddyDoneT done, void *user);       // 0x1BE6E0 (this=EAX, done=ECX, user=EDX; ret 4)
    int  Ignore(const char *name, BuddyDoneT done, void *user);        // 0x1BE710 (this=EAX, done=ECX, user=EDX; ret 4)

public:
    char          m_user[0x64];         // +0x000
    char          m_password[0x64];     // +0x064
    char          m_locale[3];          // +0x0C8
    bool          m_kicked;             // +0x0CB
    bool          m_busy;               // +0x0CC
    int           m_state;              // +0x0D0
    int           m_error;              // +0x0D4
    // Completion callbacks of the pending buddy requests (online_008), each with its user value;
    // online_007's Reset clears them through the array views.
    BuddyDoneT    m_blockDone;          // +0x0D8
    void         *m_blockUser;          // +0x0DC
    union {
        int       m_E0[6];              // +0x0E0
        struct {
            BuddyDoneT m_addDone;       // +0x0E0
            void      *m_addUser;       // +0x0E4
            BuddyDoneT m_inviteDone;    // +0x0E8
            void      *m_inviteUser;    // +0x0EC
            BuddyDoneT m_F0Done;        // +0x0F0 events 2 and 4
            void      *m_F0User;        // +0x0F4
        };
    };
    BuddyDoneT    m_F8Done;             // +0x0F8 events 3 and 4 (passed itself as the user value)
    int           m_FC;
    int           m_100[2];             // +0x100
    union {
        int       m_108[2];
        struct {
            BuddyDoneT m_respondDone;   // +0x108
            void      *m_respondUser;   // +0x10C
        };
    };
    union {
        int       m_110[2];             // +0x110
        struct {
            BuddyErrorT m_110Done;      // +0x110 event 7
            void       *m_110User;      // +0x114
        };
    };
    BuddyApiRefT *m_ref;                // +0x118
    int           m_presence;           // +0x11C
    bool          m_connected;          // +0x120
    bool          m_created;            // +0x121
    char          m_language;           // +0x122
};

#endif
