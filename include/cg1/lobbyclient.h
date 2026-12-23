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
int  RankQueryFunc_21AD80(RankQueryT *query, int a, int b);                       // 0x21AD80 (p355: added, placeholder name; cdecl, called (q, 0, -0x5b))

// Tagged "KEY=value" text records.
int  TagFieldSetNumber(char *buf, int size, const char *tag, int value);      // 0x213630
int  TagFieldSetString(char *buf, int size, const char *tag, const char *value); // 0x213970
int  TagFieldSetDate(char *buf, int size, const char *tag, unsigned value);  // 0x213C50
int  TagFieldSetFlags(char *buf, int size, const char *tag, unsigned value);    // 0x2136E0 (r3_cg1: added, placeholder name)

// The lobby connection: sends a four-character command with a tagged record.
int  LobbyApiRequest(LobbyApiRefT *lobby, int command, const char *record, LobbyCallbackT callback,
                  void *user);                                                // 0x216500

// HTTP transfers (news and web text).
struct ProtoHttpRefT;
ProtoHttpRefT *ProtoHttpCreate(int bufSize);                                  // 0x219020 (W4C: added)
int  ProtoHttpGet(ProtoHttpRefT *http, const char *url, int mode);            // 0x219570 (W4C: added)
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

struct SLobbyPlayer                        // 0x64 bytes
{
    int  m_id;                             // +0x00
    char m_name[0x60];                     // +0x04
};

struct SLobbyGame
{
    char m_pad00[4];
    char m_name[0x34];                     // +0x04
    char m_owner[0x20];                    // +0x38
    char m_pad58[0x114 - 0x58];
    unsigned m_sysFlags;                   // +0x114
    char m_pad118[0x11c - 0x118];
    int  m_maxPlayers;                     // +0x11C
    char m_pad120[0x1bc - 0x120];
    int  m_numPlayers;                     // +0x1BC
    SLobbyPlayer m_players[1];             // +0x1C0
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

// r4_cg1 additions: callback and record types of the new slots.
typedef void (*LobbyListenerT)(int, int);
// Slots 18 callback (0x1BB5B0): one player-list entry.
typedef void (*LobbyPlayerListCb)(const char *name, int id, bool self, int, int, int, const char *, bool last, void *user);
// The game description the screens hand to slot 42 (0x1BC3A0) and read back from slot 44 (0x1BC640).
struct SLobbyGameParams
{
    int         m_userId;               // +0x00 (out of slot 44)
    const char *m_name;                 // +0x04
    int         m_08;                   // +0x08 (written 0 by slot 44)
    int         m_params[3];            // +0x0C three integers ("USERPARAMS")
    LobbyListenerT m_playersCb;         // +0x18
    int         m_playersArg;           // +0x1C
    LobbyListenerT m_leaveCb;           // +0x20
    int         m_leaveArg;             // +0x24
};


// Slot 15 callback (0x1BB040): one game-list entry; false stops the walk.
typedef bool (*LobbyGameListCb)(const char *name, int id, int a, int b, int c, int players, int d, int e,
                                int f, int g, int h, int i, int j, int flags, void *user);

typedef LobbyPlayerListCb PlayerListCb;   // slot 17 reports one entry with the same callback as ListPlayers

// The new-account form (0x1BA310, 'accc'); every text field is a C string.
struct SLobbyAccount
{
    const char *m_name;                 // +0x00 NAME
    const char *m_password;             // +0x04 PASS
    const char *m_mail;                 // +0x08 MAIL
    const char *m_parentMail;           // +0x0C PMAIL (optional)
    const char *m_born;                 // +0x10 BORN
    const char *m_gender;               // +0x14 GEND
    const char *m_from;                 // +0x18 FROM
    const char *m_lang;                 // +0x1C LANG
    bool        m_spamA;                // +0x20
    bool        m_spamB;                // +0x21
};

// The game CLobbyClient::CreateGame (slot 43, 0x1BC480) hosts.
struct SLobbyCreateParams
{
    const char *m_name;                 // +0x00
    const char *m_password;             // +0x04
    int         m_maxSize;              // +0x08
    int         m_params[8];            // +0x0C "PARAMS"
    LobbyListenerT m_playersCb;         // +0x2C
    int         m_playersArg;           // +0x30
    LobbyListenerT m_leaveCb;           // +0x34
    int         m_leaveArg;             // +0x38
};

class CLobbyClient
{
public:
    // Slots decompiled in C_vt_003AC6F8.cpp have names; the rest keep VfnNN placeholders.
    virtual void Reset(int unused);     // slot 0, 0x1B9090 (ret 4)
    virtual void Vfn01(); virtual void Vfn02();
    virtual int  GetRequestStatus();    // slot 3 (+0x0C), 0x1B99D0
    virtual void Vfn04(); virtual void Vfn05();
    virtual int  GetGameCount(int unused);  // slot 6, 0x1B9890 (always 0)
    virtual void Vfn07(); virtual void Vfn08();
    virtual int  Logout();              // slot 9, 0x1BAA40
    virtual void Vfn10();
    virtual int  CreateIdentGame(const SLobbyCreateParams *params);   // slot 11, 0x1BAAF0 (ret 4, p166_cg1): 'gcre' (same parameters as CreateGame)
    virtual void Vfn12(); virtual void Vfn13(); virtual void Vfn14();
    virtual int  ListGamesRange(int first, int count, int unused, LobbyGameListCb cb, void *ctx);   // slot 15, 0x1BB040 (ret 0x14, p156_cg1)
    virtual void Vfn16();
    virtual int  Vfn17(int index, PlayerListCb cb, void *ctx);  // slot 17, 0x1BB4B0 (ret 0xC): one list entry to cb
    virtual void Vfn18(); virtual void Vfn19();
    virtual int  AbortRequest();        // slot 20, 0x1BB910
    virtual int  GetErrorText(char *out);   // slot 21, 0x1BBB30 (ret 4)
    virtual int  GetRequestStatus2(int a, int b);   // slot 22, 0x1BBB60 (ret 8)
    virtual bool IsLoggedIn();          // slot 23, 0x1BC810
    virtual int  GetUserId();           // slot 24, 0x1BC800
    virtual void StartGame();           // slot 25, 0x1BB920 ('gsta')
    virtual bool IsGameRanked();        // slot 26, 0x1BB970 (sysflags bit 19)
    virtual void ClearGameRanked();     // slot 27, 0x1BB980 ('gset')
    virtual void Vfn28();
    virtual bool PopMessage(char **text, int *size, int unused);   // slot 29, 0x1BBAE0 (ret 0xC)
    virtual int  GetHostPlayerId();     // slot 30 (+0x78), 0x1BBB70
    virtual int  GetOwnPlayerId();      // slot 31, 0x1BBBE0
    virtual void FindUserByMail(const char *mail);  // slot 32, 0x1BBC40 ('lost')
    virtual void FindUserByName(const char *name);  // slot 33, 0x1BBCA0 ('lost')
    virtual bool SetPresenceCallback(int a, int b); // slot 34, 0x1BBD00
    virtual void *GetGameList();        // slot 35, 0x1BC7C0 (+0x2C4)
    virtual void QueryOnline(const char *persona, int a, int b);   // slot 36, 0x1BBD20 ('onln')
    virtual void Vfn37(); virtual void Vfn38(); virtual void Vfn39();
    virtual void *GetRoom(int index);   // slot 40, 0x1BC380 (+0x274, 16 bytes each)
    virtual bool IsGameOwner();         // slot 41 (+0xA4), 0x1BC7D0: m_game->m_owner == m_userName
    virtual void Vfn42(); virtual int  CreateGame(const struct SLobbyCreateParams *params);   // slot 43, 0x1BC480 (ret 4, p158_cg1)
    virtual void Vfn44(); virtual void Vfn45();
    virtual void Vfn46(); virtual void Vfn47(); virtual void Vfn48();
    virtual bool SetBuddyCallback(int a, int b);    // slot 49, 0x1BC8C0
    virtual void Vfn50();
    virtual void *GetRoomInfo();        // slot 51, 0x1BC9F0 (m_room + 0x1C)
    virtual bool IsConnected();         // slot 52, 0x1BC7F0

    // Former placeholders of the named slots (non-virtual, never defined in the game source; kept
    // so older harness stub lists still compile).
    void Vfn00(); void Vfn03(); void Vfn06(); void Vfn09(); void Vfn20(); void Vfn21(); void Vfn22();
    void Vfn23(); void Vfn24(); void Vfn25(); void Vfn26(); void Vfn27(); void Vfn29(); void Vfn30();
    void Vfn31(); void Vfn32(); void Vfn33(); void Vfn34(); void Vfn35(); void Vfn36(); void Vfn40();
    void Vfn41(); void Vfn49(); void Vfn51(); void Vfn52();

    int  CancelRequest();               // 0x1BB020 (this=EAX); returns the ICF'd getter 0x1B35F0's value (request+0x18, the result count; 0 without a request) (p526_fe: was void)
    // W4C: lobby vtable slot 12 (0x1BAD70, this=ECX, request on the stack, ret 4), called directly
    // by the password screen (frontend/online/onlinefe.h has SLobbyRequest).
    int  Join(const struct SLobbyRequest *request);
    void RegisterAccount(const struct SLobbyAccount *account);   // 0x1BA310 (this=ESI, account=EDI; p158_cg1): 'accc' request
    int  GetFreeSlots();                // 0x1BCA00 (this=EAX): 0 unless connected to a game
    // 0x1BC900 (this=ECX, ret 8; lobby vtable slot 50 called directly): sends the game's state record
    // (r1-frontend: added; placeholder name and argument meanings).
    void Func_1BC900(const void *record, int mode);
    void Func_1BAF70();                 // 0x1BAF70 (this=ECX; r1-frontend: added, placeholder name)

    // r4_cg1 additions (placeholder names). Slots 2, 8, 18, 28, 38, 42 and 44 are still the VfnNN
    // placeholders above; these are their real bodies (see docs of the report: slot conversion pending).
    bool CheckJoined();                 // 0x1B9EE0 (this=ESI): waits for our name to show up in m_request's game
    bool ProcessLoginState();           // 0x1B9C80 (this=ESI; harness stand-in only)
    int  UpdateState();                 // 0x1BA110 (slot 2, this=ECX): the per-frame poll, returns the request status
    int  OpenSession(const char *name, int port);   // 0x1BA970 (slot 8, this=ECX, ret 8)
    int  ListPlayers(int first, int last, LobbyPlayerListCb cb, void *ctx);   // 0x1BB5B0 (slot 18, ret 0x10)
    void SendBytesChat(const char *bytes, int count);   // 0x1BB9F0 (slot 28, ret 8): 'mesg' carrying "n,b0,b1,..."
    int  SelectRoom(int id);            // 0x1BC150 (slot 38, ret 4): 'move' to room `id`
    void SetGameParams(const SLobbyGameParams *params);   // 0x1BC3A0 (slot 42, ret 4): 'gset' USERPARAMS
    int  GetGameParams(SLobbyGameParams *out);   // 0x1BC640 (slot 44, ret 4)

    // r1_cg1 additions (placeholder names). Non-virtual helpers of C_vt_003AC6F8.cpp.
    bool PlayersChanged();              // 0x1B98A0 (this on the stack, ret 4; harness stand-in only)
    int  SendGameLeave();               // 0x1B9970 (this=ESI): 'glea' for m_game, always 2
    bool PollPlugState();               // 0x1B9A10 (this=ESI): cable-unplugged counter, logs out after 10 polls
    bool NotifyPlayersChanged();        // 0x1BA0E0 (this=ESI): PlayersChanged() then the players callback (-1, arg)
    bool CheckHostPresent();            // 0x1B9FE0 (this=EAX): leaves the game after 1000 polls without an owner
    void GetBuddyServer(char *host, int size, int *port);   // 0x1BA780 (this=EAX, ret 0xC)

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
    // 0x1B9480 (this=ECX, six stack arguments, ret 0x18) (W4C: added; placeholder name): opens the
    // lobby connection with the session's two completion callbacks.
    bool Func_1B9480(int port, void (*cbA)(void *), void *userA, void (*cbB)(void *), void *userB,
                     int language);
    int  LeaveGame();                                                   // 0x1BD550
    int  MoveToLobby();                                                 // 0x1BD5F0
    void ReportPlayer(int feedback, const char *persona);               // 0x1BD630 (feedback=EAX, this on the stack)
    int  ReceiveWebText();                                              // 0x1BD6F0
    void FreeWebText();                                                 // 0x1BD830
    void GetGameInfo(struct SLobbyGameInfo *out);                       // 0x1BC710 (this=ECX, ret 4; W4C: added, placeholder name)
    bool GetPlayerPing(const char *name, int *out);                     // 0x1BB530 (this=EDI, ret 8; W4C: added, placeholder name)
    void GetConfigUrl(char *buf, int size);                             // 0x1BA710 (this=ESI, ret 8; 'conf' text; W4C: added)
    void GetTosUrl(char *buf, int size);                                // 0x1BA6A0 (this=ESI, ret 8; r2_cg1: added, 'TOSAC_URL' of the 'conf' text)
    void SendSpam(bool agreed, bool accepted);                          // 0x1BA620 (this=ESI, agreed=EDX, accepted=ECX; esc122: declared in the SPAM flag order, the only call site sets ECX up first)
    bool HandleSessionDrop();                                           // 0x1B9A60 (this=ESI; r2_cg1: added, placeholder name)
    bool CheckSelfPresent();                                            // 0x1B9AD0 (this=ESI; r2_cg1: added, placeholder name)
    bool DispatchListDone();                                            // 0x1B9C10 (this=ESI; r2_cg1: added, placeholder name)
    // r3_cg1 additions (placeholder names).
    bool CheckSelfListed();             // 0x1BA050 (this=ESI): leaves the game once our id is missing from m_request's list
    bool CheckKicked();                 // 0x1B9B40 (this=ESI): leaves the game once our name is missing from the player list
    // 0x1BC090 (this=ECX, ret 8; the vtable's slot 37): reports each buddy-list entry to `cb`.
    typedef bool (*BuddyListCb)(int id, const char *name, int a, int b, bool last, void *ctx);
    void ListBuddies(BuddyListCb cb, void *ctx);
    // 0x1BC250 (this=ECX, ret 0xC; the vtable's slot 39): fetches the news record `id` ('news').
    typedef void (*NewsHookT)(int ok, const char *record, int arg);
    void RequestNews(int id, NewsHookT hook, int arg);
    bool SendChat(const char *text);    // 0x1BC820 (this=ECX, ret 4; the vtable's slot 48): 'mesg' with TEXT/ATTR
    int  UnlockGame();                                                  // 0x1BD870
    int  LockGame();                                                    // 0x1BD8F0
    void *FindListEntry(int id);        // 0x1BD970 (this=EDI, id=EBX): entry+0x198 of id in m_3f0's list
    // 0x1BB370 (this=ECX, callback and user pointer on the stack, ret 8): asks for the game list (W4C: added; placeholder name).
    typedef bool (*ListCallback)(char *name, int a, int b, unsigned c, int d, int e, int f, int g, unsigned h, unsigned i, int j, int k, int l, unsigned char flags, void *user);
    int  ListGames(void *callback, void *user);     // p115: returns 2 when the callback stops the walk, else the request status
    // p115 additions (placeholder names for slots 10 and 46).
    void Login(const char *name, const char *pass, int unused);     // 0x1BA7E0 (slot 10, this=ECX, ret 0xC): 'NAME'/'PASS'/'TOS' then the 'GTAG' session send
    int  StartListGames(int count, int room, bool async, void *cb, int arg);   // 0x1BB1E0 (slot 46, this=ECX, ret 0x14): 'gsea' request

    // Values of m_error while ProcessLoginState runs the login sequence.
    enum LoginState {
        LOGIN_IDLE = 0,
        LOGIN_WAIT_SELF_INFO = 1,       // waiting for our own account info
        LOGIN_WAIT_LOOKUP = 2,          // waiting for the 'gget' lookup reply
        LOGIN_PICK_ROOM = 3,            // list the rooms, move into ours
        LOGIN_WAIT_MOVE = 4             // waiting for the room move reply
    };

    LobbyApiRefT *m_lobby;              // +0x04
    void       *m_session;              // +0x08 destroyed by 0x21B0A0 on logout
    char        m_pad0c[0x10 - 0x0c];
    int         m_error;                // +0x10
    bool        m_busy;                 // +0x14
    bool        m_aborted;              // +0x15
    bool        m_failed;               // +0x16
    char        m_pad17;
    int         m_resultCount;          // +0x18
    int         m_1c;                   // +0x1C
    bool        m_connected;            // +0x20
    bool        m_21;                   // +0x21
    bool        m_loggedIn;             // +0x22
    char        m_pad23;
    bool        m_resultReady;          // +0x24
    bool        m_25;                   // +0x25
    char        m_pad26[0x28 - 0x26];
    int         m_28;                   // +0x28
    char        m_pad2c[0x30 - 0x2c];
    int         m_userId;               // +0x30
    int         m_34;                   // +0x34
    SLobbyGame *m_game;                 // +0x38
    int         m_3c;                   // +0x3C
    char        m_slot[8][0x24];        // +0x40: 8 entries of 0x24 (first byte cleared by 0x1B9480)
    char       *m_room;                 // +0x160
    int         m_164;                  // +0x164
    bool        m_168;                  // +0x168
    char        m_pad169[0x274 - 0x169];
    char        m_rooms[5][0x10];       // +0x274
    char        m_gameList[0x348 - 0x2c4];  // +0x2C4
    char        m_gameName[0x3a8 - 0x348];  // +0x348
    char        m_userName[0x20];       // +0x3A8
    char        m_pad3c8[0x3d4 - 0x3c8];
    int         m_3d4[4];               // +0x3D4 (the open call's port and callbacks)
    void       *m_3e4;                  // +0x3E4
    void       *m_request;              // +0x3E8 pending request handle (0x1BB020)
    void       *m_3ec;                  // +0x3EC
    void       *m_3f0;                  // +0x3F0
    char        m_pad3f4[0x3fc - 0x3f4];
    char        m_errorText[0x40c - 0x3fc]; // +0x3FC
    int         m_presenceCb[2];        // +0x40C
    char        m_pad414[0x438 - 0x414];
    int         m_onlineArgs[2];        // +0x438
    char        m_pad440[0x46c - 0x440];
    int         m_46c;                  // +0x46C
    char        m_pad470[0x478 - 0x470];
    int         m_478;                  // +0x478
    int         m_47c;                  // +0x47C
    int         m_480;                  // +0x480
    int         m_484;                  // +0x484
    int         m_buddyCb[2];           // +0x488
    int         m_490[4];               // +0x490 (-1 = none)
    RankQueryT *m_rankQuery;            // +0x4A0
    int         m_4a4;                  // +0x4A4
    int         m_4a8;                  // +0x4A8
    char        m_pad4ac[0x4b0 - 0x4ac];
    void       *m_4b0;                  // +0x4B0
    bool        m_4b4;                  // +0x4B4
    char        m_pad4b5[0x4b8 - 0x4b5];
    const char *m_language;             // +0x4B8 "en"
    ProtoHttpRefT *m_webHttp;           // +0x4BC
    int         m_webReceived;          // +0x4C0
    int         m_webSize;              // +0x4C4
    char       *m_webText;              // +0x4C8
    short       m_webPollsLeft;         // +0x4CC
    bool        m_4ce;                  // +0x4CE
    bool        m_4cf;                  // +0x4CF
};
typedef char CheckSize_CLobbyClient[sizeof(CLobbyClient) == 0x4D0 ? 1 : -1];   // the buddy client follows

// Completion callbacks, in the lobby client's own file: the generic one (0x1BACE0, also used for
// rank queries) and the game-leave one (0x1BAF10).
void LobbyCallback(LobbyApiRefT *lobby, int event, void *user);
void LobbyGameCallback(LobbyApiRefT *lobby, int event, void *user);
void LobbyOptsCallback(LobbyApiRefT *lobby, int event, void *user);       // 0x1BA230 (r4_cg1: reply of the 'accc' request, OPTS room names)

// An event as the lobby library hands it to the callbacks (the `event` argument is its address).
struct SLobbyEvent
{
    char  m_pad00[8];
    int   m_type;                       // +0x08 four-character code ('play', ...)
    int   m_error;                      // +0x0C 0 = success
    const char *m_record;               // +0x10 tagged reply record
};

void NullFunction();                    // 0x020CD0 (src/app/app_003.cpp: the empty ICF-folded function, passed as the ignore callback)
int  LobbyTranslateError(int code);     // 0x1BCA20 (code=ECX): lobby error code -> client status
void LobbyOnlineCallback(LobbyApiRefT *lobby, int event, void *user);   // 0x1BBF20
void LobbyOnlineInfoCallback(LobbyApiRefT *lobby, int event, void *user);   // 0x1BBD90 (p156_cg1: reply of the follow-up gget)
void LobbyPlayCallback(LobbyApiRefT *lobby, int event, void *user);     // 0x1B9210
void LobbyMsgCallback(LobbyApiRefT *lobby, int event, void *user);      // 0x1B9230 (p238_cg1: queues 'T' number lists / hands text to the buddy callback)
void LobbyEventTrace(LobbyApiRefT *lobby, const SLobbyEvent *ev);       // 0x020CD0 (the ICF-folded empty function, called with two arguments here)
void LobbyRoomCallback(LobbyApiRefT *lobby, int event, void *user);     // 0x1BA4B0 (r1_cg1: reply with 'ROOM')
void LobbyJoinCallback(LobbyApiRefT *lobby, int event, void *user);     // 0x1BAD10 (r1_cg1: reply with 'NAME')
// 0x1B8EF0 (out=EBX, str=EAX; r1_cg1): "a,b,c,..." -> nine integers.
void LobbyParseInts(int *out, const char *str);
// 0x1B8FD0 (out=EBX, str=EAX; r3_cg1): the same for three integers, all -1 for an empty string.
void LobbyParseInts3(int *out, const char *str);
// 0x1B90F0 / 0x1B9180 (r3_cg1): server push callbacks ('kick'/'newsw'; 'disc').
void LobbyPushCallback(LobbyApiRefT *lobby, int event, void *user);
void LobbyDiscCallback(LobbyApiRefT *lobby, int event, void *user);
void LobbyCountCallback(LobbyApiRefT *lobby, int event, void *user);    // 0x1BB310
// r2_cg1 additions (placeholder names).
void LobbyIdentCallback(LobbyApiRefT *lobby, int event, void *user);    // 0x1BAA70 (reply with 'IDENT' and 'NAME')
void LobbyNewCallback(LobbyApiRefT *lobby, int event, void *user);      // 0x1BC310 (success code is 'new0' + m_46c)
// 0x1BA900: a session-level completion callback (pinned: the library calls it).
void LobbySessionCallback(int a, int b, int status, CLobbyClient *client);
// 0x1B8E80 / 0x1B8F60 (stdcall, ret 8): "%d," joined into `out` for nine / three integers.
void __stdcall LobbyFormatInts9(const int *values, char *out);
void __stdcall LobbyFormatInts3(const int *values, char *out);

// The online library's memory hooks, called from the (non-LTCG) EA library: cdecl.
extern "C" void  DirtyMemFree(void *mem);     // 0x1B9050
extern "C" void *DirtyMemAlloc(int size);     // 0x1B9070

extern "C" {
void LobbyApiDestroySession(void *session);                     // 0x21B0A0
void LobbyApiLogout(LobbyApiRefT *lobby, int flags);            // 0x216190
void LobbyApiSetPlayInfo(char *info, const char *record);       // 0x216810
void LobbyApiCancel(void *request);                             // 0x1B35F0 (ICF-folded no-op getter)
int  _stricmp(const char *a, const char *b);
const char *TagFieldFind(const char *record, const char *tag);   // 0x2134B0 (also cg1/netconn.h)
int  TagFieldGetNumber(const char *field, int defval);          // 0x213DA0
struct LobbyInfoT;
LobbyInfoT *LobbyApiGetInfo(LobbyApiRefT *lobby, int tag);       // 0x216460 (r1_cg1: also declared in frontend/online/screens_C_vt_003ABF34.h)
void LobbyApiCloseList(LobbyApiRefT *lobby, int kind, void *handle);   // 0x2163B0 (r1_cg1: placeholder)
void LobbyApiDelHandler(LobbyApiRefT *lobby, int id);             // 0x2162F0 (r1_cg1: placeholder)
void LobbyApiDestroy(LobbyApiRefT *lobby);                      // 0x216EF0 (r1_cg1: placeholder)
void LobbyTrackerFree(void *p);                                     // 0x21BC30 (r1_cg1: placeholder)
// EA's list behind CLobbyClient::m_3f0 (placeholder names): count at +0x14, entries at +0x40.
int  LobbyListUpdate(void *list);                               // 0x21C310
int  LobbyListCount(void *list);                                // 0x21C230
typedef int (*LobbyListFilterT)(void *ctx, void *list, const int *entry);
void LobbyListSetFilter(void *list, int a, int b, LobbyListFilterT filter);   // 0x21C2A0 (r3_cg1: added, placeholder)
void *LobbyListGet(void *list, int index);                      // 0x21C240 (0 when out of range)
// r2_cg1 additions (placeholder names).
int  LobbyListAdvance(void *list, int advance);                 // 0x21C2D0 (bumps list+8 if `advance`; list+8 > 0)
int  LobbyRequestGetId(void *request);                          // 0x1B35F0 (ICF-folded getter of request+0x18; same address as LobbyApiCancel)
struct SSessionError { int m_w[5]; };                           // 0x14 bytes; +0x0C = error code
void LobbySessionGetInfo(void *session, SSessionError *out);   // 0x21B100
int  LobbySessionGetState(void *session);                          // 0x21B0F0
typedef void (*LobbySessionCallbackT)(int a, int b, int status, CLobbyClient *client);
int  LobbySessionSend(void *session, int id, const char *record, LobbySessionCallbackT cb, void *user);   // 0x21B5D0
// r4_cg1 additions (placeholder names).
void LobbyApiUpdate(LobbyApiRefT *lobby);                       // 0x217360
void *LobbySessionCreate(LobbyApiRefT *lobby, const char *name);   // 0x21B560
int  LobbySessionGetResult(void *session, int id);               // 0x21B0D0 (0 = ok)
void LobbySessionTransition(void *session, int kind, int flags, void *user);   // 0x21B7D0
int  LobbyTrackerGetRowSize(void *op, int which);                          // 0x21BE10 (>0 done, <0 failed, 0 pending)
}
// Library sort/filter callbacks over entries with a tagged header (+8): 0x1BBB20, 0x1BC8E0.
int LobbyEntryIsBuddy(void *ctx, void *list, const int *entry);
int LobbyCompareEntries(void *ctx, void *list, const char *a, const char *b);
extern char g_lobbyPlayInfo[];          // 0x49F550
extern int  g_lobbyMsgCount;            // 0x49FA30
extern char g_lobbyMessages[8][0x80];   // 0x49F148 (i4s: the real start of the queue, 8 texts up to g_lobbyRecord 0x49F548)

// p115 additions (0x1BA500 session callback; placeholder-named library calls).
void LobbyLoginCallback(int a, int b, int status, CLobbyClient *client);   // 0x1BA500
extern "C" {
void *LobbyTrackerCreate(LobbyApiRefT *lobby, int kind);        // 0x21BBA0
int  LobbyTrackerGetRows(void *tracker);                          // 0x21BEA0
int  LobbyTrackerSetColumn(void *tracker, int kind, const char *name);   // 0x21BD40 (p424_mix: ECX forwarded from 0x213970; 0 = accepted)
void LobbyTrackerReset(void *tracker);                          // 0x21BC20
int  LobbyTrackerGetCell(void *tracker, int a, int index, char *buf, int size);   // 0x21BE40 (p472_fe: cdecl, non-LTCG; 0 = no entry)
void LobbyTrackerSetView(void *tracker, const char *kind);      // 0x21BC50
void *LobbyApiOpenList(LobbyApiRefT *lobby, int kind, int a, int b);   // 0x216330
void LobbyListClear(void *list);                                // 0x21C070
LobbyApiRefT *LobbyApiCreate(char *tags, int a, int b);                  // 0x216E10 (tagged startup record; returns the lobby)
void *LobbyApiSetHandler(LobbyApiRefT *lobby, int kind, LobbyCallbackT cb, void *user);   // 0x216290
void LobbyListSetSort(void *list, int a, int b, int (*cmp)(void *, void *, const char *, const char *));   // 0x21C270
void LobbyListSetMode(void *list, int mode);                    // 0x21C2F0
const char *LobbyGetMachineId();                                // 0x2157E0
}

#endif
