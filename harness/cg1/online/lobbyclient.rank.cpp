// The callers of the second half of lobbyclient.cpp (0x1BD0A0-0x1BD9D0: leaderboards, feedback, web texts, locking) and the stand-ins only it needs.
#include <string.h>
#include "cg1/lobbyclient.h"
#include "common/pin.h"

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
int  TagFieldSetDate(char *buf, int size, const char *tag, unsigned value) { g_lib(11); buf[size] = *tag; return value; }
void ProtoHttpDestroy(ProtoHttpRefT *h) { g_lib((int)h + 40); }
void ProtoHttpUpdate(ProtoHttpRefT *h) { g_lib((int)h + 41); }
int  ProtoHttpStatus(ProtoHttpRefT *h, int sel) { g_lib(42); return (int)h + sel; }
int  ProtoHttpRecv(ProtoHttpRefT *h, char *buf, int min, int max) { g_lib(43); *buf = (char)min; return (int)h + max; }
int  _strnicmp(const char *a, const char *b, size_t n) { g_lib(44); return *a - *b + (int)n; }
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
PIN_FUNC(TagFieldSetDate);
PIN_FUNC(ProtoHttpDestroy);
PIN_FUNC(ProtoHttpUpdate);
PIN_FUNC(ProtoHttpStatus);
PIN_FUNC(ProtoHttpRecv);
PIN_FUNC(_strnicmp);
PIN_FUNC(strncat);

extern CLobbyClient g_lobbyClient;     // g_netSession.m_lobby, 0x57BCFC
const int g_boards[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };   // 0x3EB0A8
int g_sink;
static int (*volatile g_pick)();

// 0x6F949: `push 0x3AC234; mov esi, 0x57BCFC; call; test al, al`.
extern "C" __declspec(dllexport) int HarnessOpen()
{
    if (!g_lobbyClient.OpenRankQuery("PS2.en"))
        return 0;
    g_sink++;
    return 1;
}

// 0x6FB45: `mov esi, 0x57BCFC; call`.
extern "C" __declspec(dllexport) void HarnessClose()
{
    g_lobbyClient.CloseRankQuery();
}

// 0xB0AC0: the leaderboard screen's requests; board index in BL.
extern "C" __declspec(dllexport) int HarnessRequests(char board, int a, int around)
{
    int r = g_lobbyClient.RequestRankAroundSelf(0, g_boards[board], a, -1);
    if (r == 1) return 1;
    r = g_lobbyClient.RequestRankUsers(2, g_boards[board], a, 0, &r, board);
    if (r == 1) return 2;
    r = g_lobbyClient.RequestRankRange(1, g_boards[board], a, 0, -1);
    if (r == 1) return 3;
    g_sink += a;
    return g_lobbyClient.RequestRankSelf(0, g_boards[board], around);
}

// 0xB1A70: the results screen: find our entry, then read fields (entry in ESI from EBP).
extern "C" __declspec(dllexport) int HarnessResults(char mode)
{
    char buf[0x20];
    int own = g_lobbyClient.FindOwnRankEntry();
    if (own == -1)
        return 0;
    int other = g_lobbyClient.FindOwnRankEntry();
    g_sink += other;
    int r;
    if (mode == 8)
        r = g_lobbyClient.GetRankField(6, own, buf, sizeof(buf));
    else
        r = g_lobbyClient.GetRankField(4, own, buf, sizeof(buf));
    return r + buf[0] + own;
}

// 0xB4B10: `push 0x47E; push esi; mov edi, ebp; mov ebx, 0x57BCFC; call`.
extern "C" __declspec(dllexport) int HarnessSubmit(char *record, const char *results)
{
    g_pick();
    int r = g_lobbyClient.SubmitRanking(record, results, 0x47e);
    g_sink += *record;
    return r;
}

// 0xA4900 / 0xA71E0: `mov esi, 0x57BCFC; call`.
extern "C" __declspec(dllexport) int HarnessLeave()
{
    if (g_pick())
        return g_lobbyClient.LeaveGame();
    return g_lobbyClient.MoveToLobby() + 1;
}

struct CFeedbackScreen { char m_pad[0x44]; unsigned short m_reason; char m_pad2[6]; const char *m_persona; };

// 0x97EE0: `mov ecx, [esi + 0x4C]; movzx eax, word [esi + 0x44]; push ecx; push 0x57BCFC; call`.
extern "C" __declspec(dllexport) void HarnessReport(CFeedbackScreen *screen)
{
    g_lobbyClient.ReportPlayer(screen->m_persona, screen->m_reason);
    g_sink++;
}

// 0x8F580 / 0xA5890: `mov esi, 0x57BCFC; call`.
extern "C" __declspec(dllexport) int HarnessWeb(int *out)
{
    int n = g_lobbyClient.ReceiveWebText();
    if (n < 0) {
        g_lobbyClient.FreeWebText();
        return -1;
    }
    *out = n;
    g_lobbyClient.FreeWebText();
    return 0;
}

// 0x9EE60 / 0xA07F0.
extern "C" __declspec(dllexport) int HarnessLock(int lock)
{
    if (lock)
        return g_lobbyClient.LockGame();
    return g_lobbyClient.UnlockGame() + 1;
}

// 0xFD889: `mov ebx, eax; call` (edi = the client); the result goes to 0x2147A0.
extern "C" __declspec(dllexport) void *HarnessFind(int id)
{
    void *r = g_lobbyClient.GetMachineAddress(id);
    g_sink += id;
    return r;
}
