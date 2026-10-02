// EA online lobby client (vtable 0x3AC6F8, 53 slots), embedded in the net session at +0x937C
// (0x57BCFC). Its virtual methods live in 0x1B9090-0x1BC900; the non-virtual leaderboard query
// wrappers in 0x1BD0E0-0x1BD370 (tu 536). The only lobby-client declaration: include/net/
// netsession_min.h includes it (its older minimal view was merged here).
#ifndef CG1_LOBBYCLIENT_H
#define CG1_LOBBYCLIENT_H

// EA's non-LTCG online library (0x210000-0x221000): plain cdecl. A rank (leaderboard) query
// object; selectors are four-character codes.
struct RankQueryT;
struct LobbyApiRefT;
typedef void (*LobbyCallbackT)(LobbyApiRefT *lobby, int event, void *user);

extern "C" {
RankQueryT *RankQueryCreate(LobbyApiRefT *lobby, int flags);                  // 0x21A500
void RankQueryOpen(RankQueryT *query, const char *product, LobbyCallbackT callback, void *user); // 0x21A5D0
int  RankQueryStatus(RankQueryT *query, int selector);                        // 0x21A6E0
int  RankQuerySetRange(RankQueryT *query, int board, int first, int count);  // 0x21A770
void RankQueryReset(RankQueryT *query, int clear);                            // 0x21A860
int  RankQueryRequest(RankQueryT *query, int mode, int around, int count, const void *users,
                      int numUsers, LobbyCallbackT callback, void *user);     // 0x21A8B0
void RankQueryDestroy(RankQueryT *query);                                     // 0x21ADF0
int  RankQueryCount(RankQueryT *query);                                       // 0x21AC60
int  RankQueryGetFlags(RankQueryT *query, int entry, unsigned *flags);        // 0x21ABF0
int  RankQueryGetField(RankQueryT *query, int column, int entry, char *buf, int size); // 0x21ACA0

// Tagged "KEY=value" text records.
int  TagFieldSetNumber(char *buf, int size, const char *tag, int value);      // 0x213630
int  TagFieldSetString(char *buf, int size, const char *tag, const char *value); // 0x213970
int  TagFieldSetFlags(char *buf, int size, const char *tag, unsigned value);  // 0x213C50

// The lobby connection: sends a four-character command with a tagged record.
int  LobbyApiSend(LobbyApiRefT *lobby, int command, const char *record, LobbyCallbackT callback,
                  void *user);                                                // 0x216500

// HTTP transfers (news and web text).
struct ProtoHttpRefT;
void ProtoHttpDestroy(ProtoHttpRefT *http);                                   // 0x2190B0
void ProtoHttpUpdate(ProtoHttpRefT *http);                                    // 0x2190E0
int  ProtoHttpStatus(ProtoHttpRefT *http, int selector);                      // 0x219930
int  ProtoHttpRecv(ProtoHttpRefT *http, char *buf, int min, int max);         // 0x219A00
}

enum { HTTPSEL_BODY_SIZE = 'body' };

// The online library's allocator hooks (0x7593D4 / 0x7593D8).
extern void *(*g_onlineAlloc)(int size, int flags);
extern void  (*g_onlineFree)(void *mem);

// Player feedback categories for LOBBYCMD_REPORT.
enum EPlayerFeedback
{
    FEEDBACK_HONEST,
    FEEDBACK_GOOD_SESSION,
    FEEDBACK_BAD_NAME,
    FEEDBACK_CHEATING,
    FEEDBACK_SCREAMING,
    FEEDBACK_HARASSMENT,
    FEEDBACK_LANGUAGE,
    FEEDBACK_LANGUAGE_VOICE,
};

enum { LOBBYGAME_SYSFLAG_LOCKED = 0x1000 };

enum
{
    LOBBYCMD_RANK       = 'rank',
    LOBBYCMD_MOVE       = 'move',
    LOBBYCMD_GAMEDELETE = 'gdel',
    LOBBYCMD_GAMELEAVE  = 'glea',
    LOBBYCMD_GAMESET    = 'gset',
    LOBBYCMD_REPORT     = 'rept',
};

enum { LOBBY_RECORD_SIZE = 0x400 };

// Shared lobby state owned by the lobby client's own file.
struct SRankPlayer
{
    char m_name[0x64];
};
extern char        *g_lobbyRecord;         // 0x49F548, LOBBY_RECORD_SIZE bytes
extern unsigned     g_rankWhen;            // 0x49F674
extern char         g_rankAuth[];          // 0x49F678
extern int          g_rankNumPlayers;      // 0x49F70C
extern SRankPlayer  g_rankPlayers[];       // 0x49F714

struct SLobbyGame
{
    char m_pad00[4];
    char m_name[0x34];                     // +0x04
    char m_owner[0x20];                    // +0x38
    char m_pad58[0x114 - 0x58];
    unsigned m_sysFlags;                   // +0x114
};

enum
{
    RANKSEL_CATEGORIES = 'cate',
    RANKSEL_LIST       = 'list',
};

// Result of CLobbyClient::GetRequestStatus (slot 3, 0x1B99D0).
enum ELobbyRequestStatus
{
    LOBBYREQ_PENDING = 0,
    LOBBYREQ_FAILED  = 1,
    LOBBYREQ_DONE    = 2,
};

class CLobbyClient
{
public:
    virtual void Vfn00(); virtual void Vfn01(); virtual void Vfn02();
    virtual int  GetRequestStatus();    // slot 3 (+0x0C), 0x1B99D0
    virtual void Vfn04(); virtual void Vfn05(); virtual void Vfn06(); virtual void Vfn07();
    virtual void Vfn08(); virtual void Vfn09(); virtual void Vfn10(); virtual void Vfn11();
    virtual void Vfn12(); virtual void Vfn13(); virtual void Vfn14(); virtual void Vfn15();
    virtual void Vfn16(); virtual void Vfn17(); virtual void Vfn18(); virtual void Vfn19();
    virtual void Vfn20(); virtual void Vfn21(); virtual void Vfn22(); virtual void Vfn23();
    virtual void Vfn24(); virtual void Vfn25(); virtual void Vfn26(); virtual void Vfn27();
    virtual void Vfn28(); virtual void Vfn29();
    virtual int  GetHostPlayerId();     // slot 30 (+0x78), 0x1BBB70
    virtual void Vfn31(); virtual void Vfn32(); virtual void Vfn33(); virtual void Vfn34();
    virtual void Vfn35(); virtual void Vfn36(); virtual void Vfn37(); virtual void Vfn38();
    virtual void Vfn39(); virtual void Vfn40();
    virtual bool IsGameOwner();         // slot 41 (+0xA4), 0x1BC7D0: m_game->m_owner == m_userName

    // 0x001BB6B0 (thiscall, ret 0x18): calls `cb` for each matching player (placeholder name and
    // argument meanings; the callback reads its sixth argument's bit 1).
    typedef bool (*PlayerCallback)(void *ctx, int a, int b, int c, int d, unsigned flags);
    void QueryPlayers(int a, int id, int b, int max, PlayerCallback cb, void *ctx);

    bool OpenRankQuery(const char *product);                            // 0x1BD0A0 (this=ESI)
    bool CloseRankQuery();                                              // 0x1BD0E0 (this=ESI)
    int  RequestRankRange(int board, int column, int sort, int around, int count);       // 0x1BD150
    int  RequestRankTop(int board, int column, int sort, int count);                     // 0x1BD1D0
    int  RequestRankUsers(int board, int column, int sort, int around, const void *users,
                          int numUsers);                                                // 0x1BD250 (numUsers=EDI)
    int  RequestRankSelf(int board, int column, int sort);                               // 0x1BD2D0
    int  GetRankField(int column, int entry, char *buf, int size);      // 0x1BD370 (this=EDI, entry=ESI)
    int  FindOwnRankEntry();                                            // 0x1BD3C0 (this=EDI)
    int  SubmitRanking(char *record, const char *results, int size);   // 0x1BD420 (this=EBX, record=EDI)
    int  LeaveGame();                                                   // 0x1BD550
    int  MoveToLobby();                                                 // 0x1BD5F0
    void ReportPlayer(int feedback, const char *persona);               // 0x1BD630 (feedback=EAX, this on the stack)
    int  ReceiveWebText();                                              // 0x1BD6F0
    void FreeWebText();                                                 // 0x1BD830
    int  UnlockGame();                                                  // 0x1BD870
    int  LockGame();                                                    // 0x1BD8F0

    LobbyApiRefT *m_lobby;              // +0x04
    char        m_pad08[0x10 - 0x08];
    int         m_error;                // +0x10
    bool        m_busy;                 // +0x14
    bool        m_aborted;              // +0x15
    bool        m_failed;               // +0x16
    char        m_pad17;
    int         m_resultCount;          // +0x18
    char        m_pad1c[0x24 - 0x1c];
    bool        m_resultReady;          // +0x24
    char        m_pad25[0x38 - 0x25];
    SLobbyGame *m_game;                 // +0x38
    char        m_pad3c[0x3a8 - 0x3c];
    char        m_userName[0x20];       // +0x3A8
    char        m_pad3c8[0x4a0 - 0x3c8];
    RankQueryT *m_rankQuery;            // +0x4A0
    char        m_pad4a4[0x4bc - 0x4a4];
    ProtoHttpRefT *m_webHttp;           // +0x4BC
    int         m_webReceived;          // +0x4C0
    int         m_webSize;              // +0x4C4
    char       *m_webText;              // +0x4C8
    short       m_webPollsLeft;         // +0x4CC
};
typedef char CheckSize_CLobbyClient[sizeof(CLobbyClient) == 0x4D0 ? 1 : -1];   // the buddy client follows

// Completion callbacks, in the lobby client's own file: the generic one (0x1BACE0, also used for
// rank queries) and the game-leave one (0x1BAF10).
void LobbyCallback(LobbyApiRefT *lobby, int event, void *user);
void LobbyGameCallback(LobbyApiRefT *lobby, int event, void *user);

#endif
