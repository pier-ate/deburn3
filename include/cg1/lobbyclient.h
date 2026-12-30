// EA online lobby client (vtable 0x3AC6F8, 53 slots), embedded in the net session at +0x937C
// (0x57BCFC): the game's connection to EA's online lobby (log in, rooms, games, chat, leaderboards, news). Below it also
// the functions of EA's library (src/eaonline/) it calls.
#ifndef CG1_LOBBYCLIENT_H
#define CG1_LOBBYCLIENT_H

#include "eaonline/sharedvalues.h"      // HTTPMODE_, LOBBYSESSION_

// EA's online library (0x210000-0x221000): plain cdecl. A rank (leaderboard) query
// object; selectors are four-character codes.
struct RankQueryT;
struct LobbyApiRefT;
typedef void (*LobbyCallbackT)(LobbyApiRefT *lobby, int event, void *user);

extern "C" {
RankQueryT *RankQueryCreate(LobbyApiRefT *lobby, int flags);                  // 0x21A500
void RankQueryOpen(RankQueryT *query, const char *product, LobbyCallbackT callback, void *user); // 0x21A5D0
int  RankQueryStatus(RankQueryT *query, int selector);                        // 0x21A6E0
int  RankQuerySelectBoard(RankQueryT *query, int group, int sub, int entry);  // 0x21A770
void RankQueryReset(RankQueryT *query, int clear);                            // 0x21A860
int  RankQueryRequest(RankQueryT *query, int unused, int first, int count, const void *users,
                      int numUsers, LobbyCallbackT callback, void *user);     // 0x21A8B0
void RankQueryDestroy(RankQueryT *query);                                     // 0x21ADF0
int  RankQueryCount(RankQueryT *query);                                       // 0x21AC60
int  RankQueryGetFlags(RankQueryT *query, int entry, unsigned *flags);        // 0x21ABF0
int  RankQueryGetField(RankQueryT *query, int column, int entry, char *buf, int size); // 0x21ACA0
int  RankQueryGetSize(RankQueryT *query, int a, int b);                       // 0x21AD80 (called (q, 0, -0x5b))

// Tagged "KEY=value" text records.
int  TagFieldSetNumber(char *buf, int size, const char *tag, int value);      // 0x213630
int  TagFieldSetString(char *buf, int size, const char *tag, const char *value); // 0x213970
int  TagFieldSetDate(char *buf, int size, const char *tag, unsigned value);  // 0x213C50
int  TagFieldSetFlags(char *buf, int size, const char *tag, unsigned value);    // 0x2136E0

// The lobby connection: sends a four-character command with a tagged record.
int  LobbyApiRequest(LobbyApiRefT *lobby, int command, const char *record, LobbyCallbackT callback,
                  void *user);                                                // 0x216500

// HTTP transfers (news and web text).
struct ProtoHttpRefT;
ProtoHttpRefT *ProtoHttpCreate(int bufSize);                                  // 0x219020
int  ProtoHttpRequest(ProtoHttpRefT *http, const char *url, int mode);            // 0x219570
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
enum { LOBBYGAME_SYSFLAG_STARTED = 0x80000 };   // the owner has started the game: every console loads the event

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

// The buffer the lobby client builds its records in.
extern char        *g_lobbyRecord;         // 0x49F548, LOBBY_RECORD_SIZE bytes

struct SLobbyPlayer                        // a player in a lobby game, 0x64 bytes: EA's LobbyApiOppT (eaonline/lobbygame.h)
{
    int  m_id;                             // +0x00
    char m_name[0x10];                     // +0x04
    char m_pad14[0x40 - 0x14];
    char m_params[0x24];                   // +0x40 the player's own settings as text
};
typedef char CheckSize_SLobbyPlayer[sizeof(SLobbyPlayer) == 0x64 ? 1 : -1];

// A player as the lobby library knows it: EA's LobbyApiUserT (eaonline/lobbyapi.h).
struct SLobbyUser
{
    int      m_id;                         // +0x00
    int      m_flags;                      // +0x04
    char     m_name[0x10];                 // +0x08
    char     m_ping[8];                 // +0x18
    unsigned m_address;                    // +0x20
    int      m_rank;                         // +0x24 probably; shown under "RANK" (GetPlayerRank). EA's code calls it the room
    char     m_pad28[0x130 - 0x28];
    int      m_gameId;                     // +0x130 0 = in no game
    char     m_pad134[0x198 - 0x134];
    char     m_machineAddress[0x14];       // +0x198 what SocketLookupNew takes
};

// A room of the lobby: the beginning of EA's LobbyApiRoomInfoT.
struct SLobbyRoom
{
    int  m_id;                             // +0x00
    int  m_pad04[2];
    int  m_limit;                          // +0x0C the record's "L", probably the most players
    int  m_numPlayers;                     // +0x10
    char m_pad14[8];
    char m_name[0x24];                     // +0x1C
};

// A game in the lobby.
struct SLobbyGame
{
    int  m_id;                             // +0x00
    char m_name[0x34];                     // +0x04
    char m_owner[0x10];                    // +0x38
    int  m_roomId;                             // +0x48
    char m_pad4c[0x8c - 0x4c];
    char m_params[0x114 - 0x8c];           // +0x8C numbers as text (LobbyParseInts)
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

// Result of CLobbyClient::GetLobbyStatus (slot 3, 0x1B99D0).
enum ELobbyRequestStatus
{
    LOBBYREQ_PENDING = 0,
    LOBBYREQ_FAILED  = 1,
    LOBBYREQ_DONE    = 2,
};

// CLobbyClient::m_sessionStatus: what the player must still do before the log-in is complete.
enum ELoginNeeds
{
    LOGINNEEDS_NOTHING      = 0,
    LOGINNEEDS_TERMS        = 1,        // accept the terms
    LOGINNEEDS_MAIL_ANSWERS = 2         // answer the two questions about mail
};

// Callback and record types of the slots.
typedef void (*LobbyListenerT)(int, int);
typedef void (*LobbyNewHookT)(bool, const char *, int);         // the end of a request for the news
// The end of GetRoomUserIn (0x1BBD20): the reply of the 'onln' request.
typedef void (*LobbyOnlineHookT)(int ok, const char *name, const char *room, int ri, int gameId,
                                 bool flags, int params3, int arg);
// Slot 18 callback (0x1BB5B0): one player-list entry.
typedef void (*LobbyPlayerListCb)(const char *name, int id, bool self, int, int, int, const char *, bool last, void *user);
// The game description the screens hand to slot 42 (0x1BC3A0) and read back from slot 44 (0x1BC640).
struct SLobbyGameParams
{
    int         m_gameId;               // +0x00 (out of slot 44)
    const char *m_name;                 // +0x04
    int         m_password;                   // +0x08 (written 0 by slot 44), no reader found
    int         m_params[3];            // +0x0C three integers ("USERPARAMS")
    LobbyListenerT m_playersCb;         // +0x18
    int         m_playersArg;           // +0x1C
    LobbyListenerT m_leaveCb;           // +0x20
    int         m_leaveArg;             // +0x24
};


// Slot 15 callback (0x1BB040): one game-list entry; false stops the walk.
typedef bool (*LobbyGameListCb)(const char *name, int id, int a, int b, int c, int players, int d, int e,
                                int f, int g, int h, int i, int j, int flags, void *user);

typedef LobbyPlayerListCb PlayerListCb;   // slot 17 reports one entry with the same callback as ForAllPlayersInLobby

// The new-account form (0x1BA310, 'acct'); every text field is a C string.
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
    bool        m_contactMe;                // +0x20
    bool        m_shareInfo;                // +0x21
};

// The settings of a game: CLobbyClient::CreateGame (slot 11) makes it, ChangeGame (slot 43, 0x1BC480) changes it.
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

// KickPlayer's `reason`; only NO_LINK sends the kicked player a message.
enum EKickReason
{
    KICKREASON_HOST    = 0,             // the host chose it in the lobby's menu (CB3OnlineLobbyPage::PollKickPrompt)
    KICKREASON_NO_LINK = 3              // his console does not reach another one (CB3OnlineLobbyPage::UpdateNATData)
};

// The lobby client. Most requests end later: GetLobbyStatus says how, once a frame's Update has seen the answer.
class CLobbyClient
{
public:
    // Callback types of the slots. PlayerCallback reads its sixth argument's bit 1.
    typedef bool (*PlayerCallback)(void *ctx, int a, int b, int c, int d, unsigned flags);
    typedef bool (*BuddyListCb)(int id, const char *name, int a, int b, bool last, void *ctx);
    typedef void (*NewsHookT)(int ok, const char *record, int arg);

    // The 53 slots of vtable 0x3AC6F8, in order, bodies in lobbyclient.cpp. Calls on `g_netSession.m_lobby` itself are direct, as in
    // the game; through a `CLobbyClient *` they go through the table unless they are written `lobby->CLobbyClient::F()`.
    virtual void Construct(int unused);     // slot 0, 0x1B9090 (ret 4)
    // Slots 1, 7 and 14 must stay inline: the linker folds them into equal functions of other files.
    virtual void Destruct() {}             // slot 1: empty (0x20CD0)
    virtual int  Update();         // slot 2, 0x1BA110: the per-frame poll, returns the request status
    virtual int  GetLobbyStatus();    // slot 3 (+0x0C), 0x1B99D0
    // slot 4, 0x1B9480 (ret 0x18): opens the lobby connection with the session's two completion callbacks.
    virtual bool Prepare(int port, void (*cbA)(void *), void *userA, void (*cbB)(void *), void *userB,
                             int language);
    virtual void Release();               // slot 5, 0x1B9740
    virtual int  GetMemoryRequirements(int unused);  // slot 6, 0x1B9890 (always 0)
    virtual void SetMemoryBuffer(int a, int b) {} // slot 7: empty (0x24BA0, ret 8)
    virtual int  ConnectToServer(const char *name, int port);   // slot 8, 0x1BA970 (ret 8)
    virtual int  DisconnectFromServer();              // slot 9, 0x1BAA40
    virtual void LogInToServer(const char *name, const char *pass, int unused);     // slot 10, 0x1BA7E0 (ret 0xC): sends the session request with GTAG
    virtual int  CreateGame(const SLobbyCreateParams *params);   // slot 11, 0x1BAAF0 (ret 4): 'gcre' (same parameters as ChangeGame)
    virtual int  Join(const struct SLobbyRequest *request);     // slot 12, 0x1BAD70 (ret 4; frontend/online/onlinefe.h has SLobbyRequest)
    virtual void LeaveCurrentGame();         // slot 13, 0x1BAF70
    virtual int  EndGame() { return GetLobbyStatus(); }    // slot 14: GetLobbyStatus() through the table (0x1213A0)
    virtual int  ForAllGames(int first, int count, int unused, LobbyGameListCb cb, void *ctx);   // slot 15, 0x1BB040 (ret 0x14)
    virtual void GetNumPlayersInLobby();               // slot 16, 0x1BB690
    virtual int  GetPlayerInLobby(int index, PlayerListCb cb, void *ctx);  // slot 17, 0x1BB4B0 (ret 0xC): one list entry to cb
    virtual int  ForAllPlayersInLobby(int first, int last, LobbyPlayerListCb cb, void *ctx);   // slot 18, 0x1BB5B0 (ret 0x10)
    virtual void ForAllPlayers(int a, int id, int b, int max, PlayerCallback cb, void *ctx);   // slot 19, 0x1BB6B0 (ret 0x18): `cb` for each player of game `id`
    virtual int  AbortRequest();        // slot 20, 0x1BB910
    virtual int  GetAddressText(char *out);   // slot 21, 0x1BBB30 (ret 4): our own address as text
    virtual int  GetLobbyStatusAgain(int a, int b);   // slot 22, 0x1BBB60 (ret 8)
    virtual bool IsLoggedIn();          // slot 23, 0x1BC810
    virtual int  GetGameID();           // slot 24, 0x1BC800
    virtual void StartGame();           // slot 25, 0x1BB920 ('gsta')
    virtual bool HasLaunched();        // slot 26, 0x1BB970 (sysflags bit 19)
    virtual void LaunchComplete();     // slot 27, 0x1BB980 ('gset')
    virtual void SendBytesChat(const char *bytes, int count);   // slot 28, 0x1BB9F0 (ret 8): 'mesg' carrying "n,b0,b1,..."
    virtual bool PopMessage(char **text, int *size, int unused);   // slot 29, 0x1BBAE0 (ret 0xC)
    virtual int  GetHostPlayerId();     // slot 30 (+0x78), 0x1BBB70
    virtual int  GetOwnPlayerId();      // slot 31, 0x1BBBE0
    virtual void FindUserByMail(const char *mail);  // slot 32, 0x1BBC40 ('lost')
    virtual void FindUserByName(const char *name);  // slot 33, 0x1BBCA0 ('lost')
    virtual bool RegisterServerDisconnectCallback(int a, int b); // slot 34, 0x1BBD00
    virtual void *GetSessionKey();        // slot 35, 0x1BC7C0 (+0x2C4)
    virtual void GetRoomUserIn(const char *persona, int a, int b);   // slot 36, 0x1BBD20 ('onln')
    virtual void ForAllLobbys(BuddyListCb cb, void *ctx);    // slot 37, 0x1BC090 (ret 8): reports each room with flag 8 to `cb`
    virtual int  SelectRoom(int id);    // slot 38, 0x1BC150 (ret 4): 'move' to room `id`
    virtual void RequestNews(int id, NewsHookT hook, int arg);  // slot 39, 0x1BC250 (ret 0xC): fetches the news record `id` ('news')
    virtual void *GetAlternateAccountName(int index);   // slot 40, 0x1BC380 (+0x274, 16 bytes each)
    virtual bool IsGameOwner();         // slot 41 (+0xA4), 0x1BC7D0: m_game->m_owner == m_userName
    virtual void SetGameParams(const SLobbyGameParams *params);   // slot 42, 0x1BC3A0 (ret 4): 'gset' USERPARAMS
    virtual int  ChangeGame(const struct SLobbyCreateParams *params);   // slot 43, 0x1BC480 (ret 4)
    virtual int  GetGameParams(SLobbyGameParams *out);   // slot 44, 0x1BC640 (ret 4)
    virtual void GetGameInfo(struct SLobbyGameInfo *out);   // slot 45, 0x1BC710 (ret 4)
    virtual int  StartListGames(int count, int room, bool async, void *cb, int arg);   // slot 46, 0x1BB1E0 (ret 0x14): 'gsea' request
    // slot 47, 0x1BB370 (ret 8): the games that the search found; LOBBYREQ_DONE when the callback stops the walk, else the request status.
    virtual int  ListGames(void *callback, void *user);
    virtual bool SendChat(const char *text);    // slot 48, 0x1BC820 (ret 4): 'mesg' with TEXT/ATTR
    virtual bool RegisterChatMessageCallback(int a, int b);    // slot 49, 0x1BC8C0
    virtual void KickPlayer(const void *record, int reason);   // slot 50, 0x1BC900 (ret 8): 'gset' with KICK; EKickReason
    virtual void *GetCurrentLobbyName();        // slot 51, 0x1BC9F0 (m_room + 0x1C)
    virtual bool AmIInGame();         // slot 52, 0x1BC7F0

    // Not in the game: old names of the slots above, declared only for the test drivers in harness/.
    void Vfn00(); void Vfn03(); void Vfn06(); void Vfn09(); void Vfn20(); void Vfn21(); void Vfn22();
    void Vfn23(); void Vfn24(); void Vfn25(); void Vfn26(); void Vfn27(); void Vfn29(); void Vfn30();
    void Vfn31(); void Vfn32(); void Vfn33(); void Vfn34(); void Vfn35(); void Vfn36(); void Vfn40();
    void Vfn41(); void Vfn49(); void Vfn51(); void Vfn52();
    void Vfn01(); void Vfn02(); void Vfn04(); void Vfn07(); void Vfn08(); void Vfn10(); void Vfn12(); void Vfn13(); void Vfn14();
    void Vfn18(); void Vfn19(); void Vfn28(); void Vfn37(); void Vfn38(); void Vfn39(); void Vfn42(); void Vfn44(); void Vfn45();
    void Vfn46(); void Vfn47(); void Vfn48(); void Vfn50();

    int  GetNumRoomGames();               // 0x1BB020 (this=EAX): the number of games in our room
    void RegisterAccount(const struct SLobbyAccount *account);   // 0x1BA310 (this=ESI, account=EDI): 'acct' request
    int  GetFreeSlots();                // 0x1BCA00 (this=EAX): 0 unless connected to a game

    // Steps and checks of the per-frame poll and other helpers.
    bool CheckJoined();                 // 0x1B9EE0 (this=ESI): waits for our name to show up in m_roomGames's game
    bool ProcessLoginState();           // 0x1B9C80 (this=ESI): the steps of a login (LoginState below)

    bool PlayersChanged();              // 0x1B98A0 (this on the stack, ret 4)
    int  SendGameLeave();               // 0x1B9970 (this=ESI): 'glea' for m_game, always 2
    bool PollPlugState();               // 0x1B9A10 (this=ESI): cable-unplugged counter, logs out after 10 polls
    bool NotifyPlayersChanged();        // 0x1BA0E0 (this=ESI): PlayersChanged() then the players callback (-1, arg)
    bool CheckHostPresent();            // 0x1B9FE0 (this=EAX): leaves the game after 1000 polls without an owner
    void GetBuddyServer(char *host, int size, int *port);   // 0x1BA780 (this=EAX, ret 0xC)

    bool OpenRankQuery(const char *product);                            // 0x1BD0A0 (this=ESI)
    bool CloseRankQuery();                                              // 0x1BD0E0 (this=ESI)
    int  RequestRankRange(int group, int board, int entry, int start, int count);        // 0x1BD150
    int  RequestRankAroundSelf(int group, int board, int entry, int count);                     // 0x1BD1D0 the rows around the player himself
    int  RequestRankUsers(int group, int board, int entry, int start, const void *users,
                          int numUsers);                                                // 0x1BD250 (numUsers=EDI)
    int  RequestRankSelf(int group, int board, int entry);                               // 0x1BD2D0
    int  GetRankField(int column, int entry, char *buf, int size);      // 0x1BD370 (this=EDI, entry=ESI)
    int  FindOwnRankEntry();                                            // 0x1BD3C0 (this=EDI)
    int  SubmitRanking(char *record, const char *results, int size);   // 0x1BD420 (this=EBX, record=EDI)
    int  LeaveGame();                                                   // 0x1BD550
    int  MoveToLobby();                                                 // 0x1BD5F0
    void ReportPlayer(const char *persona, int feedback);             // 0x1BD630 (feedback=EAX, this on the stack)
    void ReportMessage(const char *persona);                          // expanded into its only caller, 0x97EE0
    void AcceptTerms();                                                 // expanded into its only caller, 0xA5AA0
    int  ReceiveWebText();                                              // 0x1BD6F0
    void FreeWebText();                                                 // 0x1BD830
    bool GetPlayerRank(const char *name, int *out);                     // 0x1BB530 (this=EDI, ret 8)
    void GetNewsUrl(char *buf, int size);                             // 0x1BA710 (this=ESI, ret 8; 'NEWS_URL' of the 'conf' text)
    void GetTosUrl(char *buf, int size);                                // 0x1BA6A0 (this=ESI, ret 8; 'TOSAC_URL' of the 'conf' text)
    void SendSpam(bool agreed, bool accepted);                          // 0x1BA620 (this=ESI, agreed=EDX, accepted=ECX); must keep this order of the parameters
    bool HandleSessionDrop();                                           // 0x1B9A60 (this=ESI)
    bool CheckSelfPresent();                                            // 0x1B9AD0 (this=ESI)
    bool DispatchListDone();                                            // 0x1B9C10 (this=ESI)
    bool CheckSelfListed();             // 0x1BA050 (this=ESI): leaves the game once our id is missing from m_roomGames's list
    bool CheckKicked();                 // 0x1B9B40 (this=ESI): leaves the game once our name is missing from the player list
    int  UnlockGame();                                                  // 0x1BD870
    int  LockGame();                                                    // 0x1BD8F0
    void *GetMachineAddress(int id);        // 0x1BD970 (this=EDI, id=EBX): the machine address of player `id` of the room, 0 = not there
    // The callback of ListGames.
    typedef bool (*ListCallback)(char *name, int a, int b, unsigned c, int d, int e, int f, int g, unsigned h, unsigned i, int j, int k, int l, unsigned char flags, void *user);

    // Values of m_loginState while ProcessLoginState runs the login sequence.
    enum LoginState {
        LOGIN_IDLE = 0,
        LOGIN_WAIT_SELF_INFO = 1,       // waiting for our own account info
        LOGIN_WAIT_LOOKUP = 2,          // still in a game: waiting for its room ('gget')
        LOGIN_PICK_ROOM = 3,            // waiting for that room in the list of rooms, then move into it
        LOGIN_WAIT_MOVE = 4             // waiting for the room move reply
    };

    LobbyApiRefT *m_lobby;              // +0x04
    void       *m_session;              // +0x08 destroyed by 0x21B0A0 on logout
    int         m_sessionStatus;        // +0x0C what the log-in still needs: 0 nothing, 1 the terms accepted, 2 the mail questions answered (terms.cpp)
    int         m_loginState;                // +0x10 LoginState
    bool        m_busy;                // +0x14
    bool        m_requestDone;              // +0x15
    bool        m_failed;               // +0x16
    char        m_pad17;
    int         m_lastError;          // +0x18
    int         m_unpluggedPolls;       // +0x1C polls without a network cable
    bool        m_inGame;            // +0x20
    bool        m_listedInGame;         // +0x21 our name has been among the game's players
    bool        m_loggedIn;             // +0x22
    bool        m_sessionOpen;          // +0x23 the connection to the lobby stands
    bool        m_sessionDropped;          // +0x24 the connection to the server has dropped (LobbyDiscCallback; HandleSessionDrop takes it)
    bool        m_joinConfirmed;        // +0x25 CheckJoined has found us in the game
    char        m_pad26[0x28 - 0x26];
    int         m_missingPolls;         // +0x28 polls in which the server said that we are in no game
    int         m_joinPolls;            // +0x2C polls since we asked to join (CheckJoined)
    int         m_gameId;               // +0x30 the game we are in (a SLobbyGame::m_id), -1 = none
    int         m_noHostPolls;          // +0x34 polls in which the game had no owner
    SLobbyGame *m_game;                 // +0x38
    int         m_lastPlayerCount;                   // +0x3C
    char        m_playerParams[8][0x24];    // +0x40 each player's SLobbyPlayer::m_params as last seen (PlayersChanged)
    char       *m_room;                 // +0x160
    int         m_roomId;               // +0x164 id of the room to move into, -1 = none
    bool        m_168;                // +0x168 no reader found
    char        m_pad169[0x274 - 0x169];
    char        m_alternateNames[5][0x10];       // +0x274
    char        m_sessionKey[0x348 - 0x2c4];  // +0x2C4
    char        m_gameName[0x20];       // +0x348 the game made or joined
    char        m_gamePassword[0x20];   // +0x368
    char        m_loginName[0x20];      // +0x388 the name the login was sent with
    char        m_userName[0x20];       // +0x3A8
    char        m_gameFlags;                  // +0x3C8 the fourth parameter of the game we made; written, never read
    char        m_pad3c9[0x3d4 - 0x3c9];
    LobbyListenerT m_playersCb;         // +0x3D4 the game's players changed
    int         m_playersArg;           // +0x3D8
    LobbyListenerT m_leaveCb;           // +0x3DC we are out of the game; its first argument is the reason (3: thrown out)
    int         m_leaveArg;             // +0x3E0
    void       *m_roomList;                  // +0x3E4
    void       *m_roomGames;              // +0x3E8 the games of the room we are in (list 5 of EA's library); our own game is looked up in it
    void       *m_foundGames;                  // +0x3EC the games that the search of StartListGames found (list 4)
    void       *m_playerList;                  // +0x3F0
    char        m_pad3f4[0x3fc - 0x3f4];
    char        m_addressText[0x40c - 0x3fc]; // +0x3FC our own address as text ("a.b.c.d")
    LobbyListenerT m_disconnectCb;      // +0x40C the connection to the lobby is lost
    int         m_disconnectArg;        // +0x410
    char        m_pad414[0x438 - 0x414];
    LobbyOnlineHookT m_onlineCb;        // +0x438 where a player is: end of GetRoomUserIn
    int         m_onlineArg;            // +0x43C
    char        m_onlineRoom[0x24];     // +0x440 the name of that player's room (RM of the reply)
    char        m_onlineRI;             // +0x464 RI of the reply
    char        m_pad465[0x468 - 0x465];
    int         m_onlineGameId;         // +0x468 the game the player is in (G of the reply), 0 = none
    int         m_newsId;                  // +0x46C
    LobbyNewHookT m_newsCb;             // +0x470
    int         m_newsArg;              // +0x474
    int         m_478;                  // +0x478 written, never read
    int         m_searchCount;                  // +0x47C
    LobbyListenerT m_searchDoneCb;      // +0x480
    int         m_searchDoneArg;                  // +0x484
    int         m_chatCb[2];           // +0x488
    int         m_handlers[4];               // +0x490 (-1 = none)
    RankQueryT *m_rankQuery;            // +0x4A0
    int         m_4a4;                  // +0x4A4 written, never read
    int         m_4a8;                  // +0x4A8 written, never read
    char        m_pad4ac[0x4b0 - 0x4ac];
    void       *m_statsTracker;                  // +0x4B0
    bool        m_statsPending;                  // +0x4B4
    char        m_pad4b5[0x4b8 - 0x4b5];
    const char *m_language;             // +0x4B8 "en"
    ProtoHttpRefT *m_webHttp;           // +0x4BC
    int         m_webReceived;          // +0x4C0
    int         m_webSize;              // +0x4C4
    char       *m_webText;              // +0x4C8
    short       m_webPollsLeft;         // +0x4CC
    bool        m_kicked;                  // +0x4CE
    bool        m_cablePlugged;                  // +0x4CF
};
typedef char CheckSize_CLobbyClient[sizeof(CLobbyClient) == 0x4D0 ? 1 : -1];   // the buddy client follows

// Completion callbacks, in the lobby client's own file: the generic one (0x1BACE0, also used for
// rank queries) and the game-leave one (0x1BAF10).
void LobbyCallback(LobbyApiRefT *lobby, int event, void *user);
void LobbyGameCallback(LobbyApiRefT *lobby, int event, void *user);
void LobbyOptsCallback(LobbyApiRefT *lobby, int event, void *user);       // 0x1BA230 (reply of the 'acct' request, OPTS = other names to choose from)

// An event as the lobby library hands it to the callbacks (the `event` argument is its address).
struct SLobbyEvent
{
    char  m_pad00[8];
    int   m_type;                       // +0x08 four-character code ('play', ...)
    int   m_error;                      // +0x0C 0 = success
    const char *m_record;               // +0x10 tagged reply record
};

void NullFunction();                    // 0x020CD0 (src/app/nullfunction.cpp: the game's empty function, passed as the callback when the answer doesn't matter)
int  LobbyTranslateError(int code);     // 0x1BCA20 (code=ECX): lobby error code -> client status
void LobbyOnlineCallback(LobbyApiRefT *lobby, int event, void *user);   // 0x1BBF20
void LobbyOnlineInfoCallback(LobbyApiRefT *lobby, int event, void *user);   // 0x1BBD90 (reply of the follow-up gget)
void LobbyPlayCallback(LobbyApiRefT *lobby, int event, void *user);     // 0x1B9210
void LobbyMsgCallback(LobbyApiRefT *lobby, int event, void *user);      // 0x1B9230 (a message of another player: bytes for g_lobbyMessages, a kick, or chat)
void LobbyEventTrace(LobbyApiRefT *lobby, const SLobbyEvent *ev);       // 0x020CD0 (the same empty function, called with two arguments here; debug output that was taken out)
void LobbyRoomCallback(LobbyApiRefT *lobby, int event, void *user);     // 0x1BA4B0 (reply with 'ROOM')
void LobbyJoinCallback(LobbyApiRefT *lobby, int event, void *user);     // 0x1BAD10 (reply with 'NAME')
// 0x1B8EF0 (out=EBX, str=EAX): "a,b,c,..." -> nine integers.
void LobbyParseInts(int *out, const char *str);
// 0x1B8FD0 (out=EBX, str=EAX): the same for three integers, all -1 for an empty string.
void LobbyParseInts3(int *out, const char *str);
// 0x1B90F0 / 0x1B9180: server push callbacks ('kick'/'news'; 'disc').
void LobbyPushCallback(LobbyApiRefT *lobby, int event, void *user);
void LobbyDiscCallback(LobbyApiRefT *lobby, int event, void *user);
void LobbyCountCallback(LobbyApiRefT *lobby, int event, void *user);    // 0x1BB310
void LobbyIdentCallback(LobbyApiRefT *lobby, int event, void *user);    // 0x1BAA70 (reply with 'IDENT' and 'NAME')
void LobbyNewCallback(LobbyApiRefT *lobby, int event, void *user);      // 0x1BC310 (success code is 'new0' + m_newsId)
// 0x1BA900: a session-level completion callback (called by the library).
void LobbySessionCallback(int a, int b, int status, CLobbyClient *client);
// 0x1B8E80 / 0x1B8F60 (stdcall, ret 8): "%d," joined into `out` for nine / three integers.
void __stdcall LobbyFormatInts9(const int *values, char *out);
void __stdcall LobbyFormatInts3(const int *values, char *out);

// The online library's memory hooks, called from EA's library.
extern "C" void  DirtyMemFree(void *mem);     // 0x1B9050
extern "C" void *DirtyMemAlloc(int size);     // 0x1B9070

extern "C" {
void LobbyApiDestroySession(void *session);                     // 0x21B0A0
void LobbyApiDisconnect(LobbyApiRefT *lobby, int flags);            // 0x216190
void LobbyApiSetPlayInfo(struct LobbyApiGameT *info, const char *record);       // 0x216810 (LobbyApiGameDecode in src/eaonline/lobbyapi.cpp)
void LobbyApiCancel(void *request);                             // 0x1B35F0 (the linker folded it into an equal getter, LobbyRequestGetId below)
int  _stricmp(const char *a, const char *b);
const char *TagFieldFind(const char *record, const char *tag);   // 0x2134B0 (also cg1/netconn.h)
int  TagFieldGetNumber(const char *field, int defval);          // 0x213DA0
struct LobbyInfoT;
LobbyInfoT *LobbyApiGetInfo(LobbyApiRefT *lobby, int tag);       // 0x216460
void LobbyApiCloseList(LobbyApiRefT *lobby, int kind, void *handle);   // 0x2163B0
void LobbyApiDelHandler(LobbyApiRefT *lobby, int id);             // 0x2162F0
void LobbyApiDestroy(LobbyApiRefT *lobby);                      // 0x216EF0
void LobbyTrackerFree(void *p);                                     // 0x21BC30
// EA's list behind CLobbyClient::m_playerList: count at +0x14, entries at +0x40.
int  LobbyListUpdate(void *list);                               // 0x21C310
int  LobbyListCount(void *list);                                // 0x21C230
typedef int (*LobbyListFilterT)(void *ctx, void *list, const int *entry);
void LobbyListSetFilter(void *list, int a, int b, LobbyListFilterT filter);   // 0x21C2A0
void *LobbyListGet(void *list, int index);                      // 0x21C240 (0 when out of range)
int  LobbyListChange(void *list, int advance);                 // 0x21C2D0 (bumps list+8 if `advance`; list+8 > 0)
int  LobbyRequestGetId(void *request);                          // 0x1B35F0 (+0x18, the number of entries of a list; same address as LobbyApiCancel)
// The server's last answer to the log in or to another request: the error code, and the text with the values it sent (+0x10).
struct SSessionError { int m_w[5]; };                           // 0x14 bytes; +0x0C = error code
void LobbySessionGetInfo(void *session, SSessionError *out);   // 0x21B100
int  LobbySessionGetState(void *session);                          // 0x21B0F0
typedef void (*LobbySessionCallbackT)(int a, int b, int status, CLobbyClient *client);
int  LobbySessionSend(void *session, int id, const char *record, LobbySessionCallbackT cb, void *user);   // 0x21B5D0
void LobbyApiUpdate(LobbyApiRefT *lobby);                       // 0x217360
void *LobbySessionCreate(LobbyApiRefT *lobby, const char *name);   // 0x21B560
int  LobbySessionGetResult(void *session, int id);               // 0x21B0D0 (0 = ok)
void LobbySessionTransition(void *session, int kind, int flags, void *user);   // 0x21B7D0
int  LobbyTrackerGetStatus(void *op, int which);                          // 0x21BE10 (>0 done, <0 failed, 0 pending)
}
// Library sort/filter callbacks over entries with a tagged header (+8): 0x1BBB20, 0x1BC8E0.
int LobbyRoomHasFlag8(void *ctx, void *list, const int *entry);
int LobbyCompareEntries(void *ctx, void *list, const char *a, const char *b);
extern struct LobbyApiGameT g_lobbyPlayInfo;    // 0x49F550 the record of the game being played (eaonline/lobbygame.h, 0x4E0 bytes)
extern int  g_lobbyMsgCount;            // 0x49FA30
extern char g_lobbyMessages[8][0x80];   // 0x49F148 (the queue: 8 texts, up to g_lobbyRecord 0x49F548)

// The login's session callback, and more of EA's library.
void LobbyLoginCallback(int a, int b, int status, CLobbyClient *client);   // 0x1BA500
extern "C" {
void *LobbyTrackerCreate(LobbyApiRefT *lobby, int kind);        // 0x21BBA0
int  LobbyTrackerGetRows(void *tracker);                          // 0x21BEA0
int  LobbyTrackerSetColumn(void *tracker, int kind, const char *name);   // 0x21BD40 (0 = accepted)
void LobbyTrackerReset(void *tracker);                          // 0x21BC20
int  LobbyTrackerGetCell(void *tracker, int a, int index, char *buf, int size);   // 0x21BE40 (0 = no entry)
void LobbyTrackerSetView(void *tracker, const char *kind);      // 0x21BC50
void *LobbyApiOpenList(LobbyApiRefT *lobby, int kind, int a, int b);   // 0x216330
void LobbyListClear(void *list);                                // 0x21C070
LobbyApiRefT *LobbyApiCreate(char *tags, int a, int b);                  // 0x216E10 (tagged startup record; returns the lobby)
void *LobbyApiSetHandler(LobbyApiRefT *lobby, int kind, LobbyCallbackT cb, void *user);   // 0x216290
void LobbyListSetSort(void *list, int a, int b, int (*cmp)(void *, void *, const char *, const char *));   // 0x21C270
void LobbyListDirty(void *list, int mode);                    // 0x21C2F0
const char *LobbyGetMachineId();                                // 0x2157E0
}

#endif
