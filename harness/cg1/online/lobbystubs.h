// Stand-ins for the lobby client's callees: EA's non-LTCG online library and the CRT are plain
// cdecl (pinned, clobbering scratch registers through g_lib); the client's own virtuals are
// defined here so the vtable exists.
#include "cg1/lobbyclient.h"
#include "common/pin.h"
#include "cg1/online/lobby_slotstubs.h"

static void (*volatile g_lib)(int);
extern "C" {
RankQueryT *RankQueryCreate(LobbyApiRefT *lobby, int flags) { g_lib(30); return (RankQueryT *)((char *)lobby + flags); }
void RankQueryOpen(RankQueryT *q, const char *product, LobbyCallbackT cb, void *user) { g_lib((int)q + *product + (int)cb + (int)user); }
int  RankQueryStatus(RankQueryT *q, int sel) { g_lib(1); return (int)q + sel; }
int  RankQuerySelectBoard(RankQueryT *q, int board, int first, int count) { g_lib(2); return (int)q + board + first + count; }
void RankQueryReset(RankQueryT *q, int clear) { g_lib((int)q + clear); }
int  RankQueryRequest(RankQueryT *q, int mode, int around, int count, const void *users, int n,
                      LobbyCallbackT cb, void *user) { g_lib(4); return (int)q + mode + around + count + (int)users + n + (int)cb + (int)user; }
void RankQueryDestroy(RankQueryT *q) { g_lib((int)q + 5); }
int  RankQueryCount(RankQueryT *q) { g_lib(6); return (int)q; }
int  RankQueryGetFlags(RankQueryT *q, int entry, unsigned *flags) { g_lib(7); *flags = entry; return (int)q; }
int  RankQueryGetField(RankQueryT *q, int column, int entry, char *buf, int size) { g_lib(8); buf[size] = (char)entry; return (int)q + column; }
int  TagFieldSetNumber(char *buf, int size, const char *tag, int value) { g_lib(9); buf[size] = *tag; return value; }
int  TagFieldSetString(char *buf, int size, const char *tag, const char *value) { g_lib(10); buf[size] = *tag; return *value; }
int  TagFieldSetDate(char *buf, int size, const char *tag, unsigned value) { g_lib(11); buf[size] = *tag; return value; }
int  LobbyApiRequest(LobbyApiRefT *lobby, int command, const char *record, LobbyCallbackT cb, void *user) { g_lib(12); return (int)lobby + command + *record + (int)cb + (int)user; }
void ProtoHttpDestroy(ProtoHttpRefT *h) { g_lib((int)h + 40); }
void ProtoHttpUpdate(ProtoHttpRefT *h) { g_lib((int)h + 41); }
int  ProtoHttpStatus(ProtoHttpRefT *h, int sel) { g_lib(42); return (int)h + sel; }
int  ProtoHttpRecv(ProtoHttpRefT *h, char *buf, int min, int max) { g_lib(43); *buf = (char)min; return (int)h + max; }
int  _strnicmp(const char *a, const char *b, size_t n) { g_lib(44); return *a - *b + (int)n; }
int  sprintf(char *buf, const char *fmt, ...) { g_lib(13); *buf = *fmt; return 0; }
char *strncat(char *dst, const char *src, size_t n) { g_lib(14); dst[n] = *src; return dst; }
}
PIN_FUNC(RankQueryCreate);
PIN_FUNC(RankQueryOpen);
PIN_FUNC(RankQueryStatus);
PIN_FUNC(RankQuerySelectBoard);
PIN_FUNC(RankQueryReset);
PIN_FUNC(RankQueryRequest);
PIN_FUNC(RankQueryDestroy);
PIN_FUNC(RankQueryCount);
PIN_FUNC(RankQueryGetFlags);
PIN_FUNC(RankQueryGetField);
PIN_FUNC(TagFieldSetNumber);
PIN_FUNC(TagFieldSetString);
PIN_FUNC(TagFieldSetDate);
PIN_FUNC(LobbyApiRequest);
PIN_FUNC(ProtoHttpDestroy);
PIN_FUNC(ProtoHttpUpdate);
PIN_FUNC(ProtoHttpStatus);
PIN_FUNC(ProtoHttpRecv);
PIN_FUNC(_strnicmp);
PIN_FUNC(sprintf);
PIN_FUNC(strncat);

void LobbyCallback(LobbyApiRefT *lobby, int event, void *user) { g_lib(event + 20); }
void LobbyGameCallback(LobbyApiRefT *lobby, int event, void *user) { g_lib(event + 21); }

#define LOBBY_V(n) void CLobbyClient::Vfn##n() { g_lib(100 + 1##n - 100); }
LOBBY_V(00) LOBBY_V(01) LOBBY_V(02) LOBBY_V(04) void CLobbyClient::Release() { g_lib(105); } LOBBY_V(06) LOBBY_V(07) LOBBY_V(08)
LOBBY_V(09) LOBBY_V(10) LOBBY_V(12) LOBBY_V(13) LOBBY_V(14) void CLobbyClient::GetNumPlayersInLobby() { g_lib(116); }
LOBBY_V(18) LOBBY_V(19) LOBBY_V(20) LOBBY_V(21) LOBBY_V(22) LOBBY_V(23) LOBBY_V(24)
LOBBY_V(25) LOBBY_V(26) LOBBY_V(27) LOBBY_V(28) LOBBY_V(29) LOBBY_V(31) LOBBY_V(32) LOBBY_V(33)
LOBBY_V(34) LOBBY_V(35) LOBBY_V(36) LOBBY_V(37) LOBBY_V(38) LOBBY_V(39) LOBBY_V(40)
int  CLobbyClient::GetPlayerInLobby(int index, PlayerListCb cb, void *ctx) { g_lib(117 + index); return (int)cb + (int)ctx; }
int  CLobbyClient::ForAllGames(int a, int b, int c, LobbyGameListCb cb, void *ctx) { g_lib(115 + a + b + c); return (int)cb + (int)ctx; }
int  CLobbyClient::GetLobbyStatus() { return m_loginState ? m_loginState : m_busy; }
int  CLobbyClient::GetHostPlayerId() { ASM_OPAQUE(); return m_lastError; }   // m30: original (0x1BBB70) contains asm
bool CLobbyClient::IsGameOwner() { return strcmp(m_game->m_owner, m_userName) == 0; }

CLobbyClient g_lobbyClient;     // g_netSession.m_lobby, 0x57BCFC
