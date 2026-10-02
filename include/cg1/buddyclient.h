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

extern "C" {
BuddyApiRefT *BuddyApiCreate(const char *product, const char *version);                      // 0x212F60
void BuddyApiSetDebug(BuddyApiRefT *ref, int level, void (*callback)());                       // 0x2111F0
void BuddyApiSetStateCallback(BuddyApiRefT *ref, BuddyStateCallbackT callback, void *user);    // 0x211250
void BuddyApiSetMsgCallback(BuddyApiRefT *ref, BuddyMsgCallbackT callback, void *user);        // 0x211280
void BuddyApiSetEventCallback(BuddyApiRefT *ref, BuddyEventCallbackT callback, void *user);    // 0x2112B0
void BuddyApiSetRosterCallback(BuddyApiRefT *ref, void (*callback)(), void *user);             // 0x2112E0
void BuddyApiSetSort(BuddyApiRefT *ref, int (*compare)(const void *, const void *));          // 0x211680
void BuddyApiDisconnect(BuddyApiRefT *ref);                                                    // 0x211BC0
void BuddyApiFlush(BuddyApiRefT *ref);                                                         // 0x212910
void BuddyApiDestroy(BuddyApiRefT *ref);                                                       // 0x211BE0
void BuddyApiSetProduct(BuddyApiRefT *ref, const char *title, int sku, const char *locale);    // 0x211220
int  BuddyApiConnect(BuddyApiRefT *ref, int addr, int port, const char *user, const char *path); // 0x212FB0
BuddyRosterT *BuddyApiFindName(BuddyApiRefT *ref, const char *name);                           // 0x2115C0
BuddyRosterT *BuddyApiFind(BuddyApiRefT *ref, int id);                                         // 0x211580
const char *BuddyRosterName(BuddyRosterT *entry);                                              // 0x211310
int  BuddyRosterState(BuddyRosterT *entry);                                                    // 0x2113B0
int  BuddyRosterFlag(BuddyRosterT *entry);                                                     // 0x211320
void BuddyApiLogin(BuddyApiRefT *ref, const char *password, const char *locale);               // 0x2116D0
void BuddyApiPresence(BuddyApiRefT *ref, int state, int info, void *user, int flags);          // 0x2116E0

const char *TagFieldFind(const char *record, const char *tag);                                 // 0x2134B0
int  TagFieldGetNumber(const char *field, int defval);                                         // 0x213DA0
int  TagFieldGetString(const char *field, char *buf, int size, const char *defval);            // 0x214040
}

// Locale names by language (0x3A78F0).
extern const char *const g_buddyLocales[];

void BuddyNullCallback();                                       // 0x20CD0 (shared empty function)
int  BuddyCompareEntries(const void *a, const void *b);        // 0x1BE780 (online_008)
int  BuddyTranslateError(int code);                             // 0x1BE3A0 (code=EAX; online_008)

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
    bool Create(const char *user, const char *password, const char *locale, char language); // 0x1BDA80 (this=ESI; ret 0x10)
    void Destroy();                                                     // 0x1BDB70 (this=ESI)
    int  Connect(const char *persona, const char *account, int addr, int port);  // 0x1BDBD0 (this=ESI; ret 8)
    int  GetBuddyName(const char *name, char *out);                    // 0x1BDC90 (this=ECX, name=EAX; ret 4)
    int  GetBuddyState(int id, int *out);                              // 0x1BDCD0 (this=ECX, id=EAX, out=ESI)
    int  GetBuddyFlag(int id, bool *out);                              // 0x1BDD50 (this=ECX, id=EAX, out=ESI)

public:
    char          m_user[0x64];         // +0x000
    char          m_password[0x64];     // +0x064
    char          m_locale[3];          // +0x0C8
    bool          m_kicked;             // +0x0CB
    bool          m_busy;               // +0x0CC
    int           m_state;              // +0x0D0
    int           m_error;              // +0x0D4
    int           m_D8[2];
    int           m_E0[6];              // +0x0E0
    int           m_F8[2];
    int           m_100[2];             // +0x100
    int           m_108[2];
    int           m_110[2];             // +0x110
    BuddyApiRefT *m_ref;                // +0x118
    int           m_presence;           // +0x11C
    bool          m_connected;          // +0x120
    bool          m_created;            // +0x121
    char          m_language;           // +0x122
};

#endif
