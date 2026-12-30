// Non-LTCG stand-ins for the EA library functions (built without /GL in the game too): opaque, pointers escape.
struct BuddyApiRefT;
struct BuddyRosterT;
struct RankQueryT;
struct LobbyApiRefT;
typedef void (*LobbyCallbackT)(LobbyApiRefT *lobby, int event, void *user);

static void (*volatile g_b9cFp)();
static const void *volatile g_b9cEsc[4];
static volatile int g_b9cR;

// 0x2115F0
extern "C" int BuddyApiRosterCount(BuddyApiRefT *r) { g_b9cEsc[0] = r; g_b9cFp(); return g_b9cR; }
// 0x211580
extern "C" BuddyRosterT *BuddyApiFind(BuddyApiRefT *r, const char *name) { g_b9cEsc[0] = r; g_b9cEsc[1] = name; g_b9cFp(); return (BuddyRosterT *)g_b9cR; }
extern "C" BuddyRosterT *BuddyApiGetRoster(BuddyApiRefT *r, int index) { g_b9cEsc[0] = r; g_b9cR = index; g_b9cFp(); return (BuddyRosterT *)g_b9cR; }
extern "C" const char *BuddyRosterName(BuddyRosterT *entry) { g_b9cEsc[0] = entry; g_b9cFp(); return (const char *)g_b9cR; }
// 0x211390
extern "C" int BuddyRosterIsFriend(BuddyRosterT *entry) { g_b9cEsc[0] = entry; g_b9cFp(); return g_b9cR; }
// 0x21A860, 0x21A770, 0x21A8B0
extern "C" void RankQueryReset(RankQueryT *q, int clear) { g_b9cEsc[0] = q; g_b9cR = clear; g_b9cFp(); }
extern "C" int RankQuerySelectBoard(RankQueryT *q, int board, int first, int count) { g_b9cEsc[0] = q; g_b9cR = board + first + count; g_b9cFp(); return g_b9cR; }
extern "C" int RankQueryRequest(RankQueryT *q, int mode, int around, int count, const void *users, int numUsers, LobbyCallbackT callback, void *user)
{
    g_b9cEsc[0] = q; g_b9cEsc[1] = users; g_b9cEsc[2] = (const void *)callback; g_b9cEsc[3] = user;
    g_b9cR = mode + around + count + numUsers;
    g_b9cFp();
    return g_b9cR;
}
// 0x1BACE0: only its address is used here.
void LobbyCallback(LobbyApiRefT *lobby, int event, void *user) { g_b9cEsc[0] = lobby; g_b9cEsc[1] = user; g_b9cR = event; }
