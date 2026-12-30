// Harness driver for src/cg1/online/buddyclient.cpp.
#include "core/inobject.h"
#include <stdio.h>
#include <string.h>
#include "cg1/buddyclient.h"
#include "common/pin.h"

// EA's buddy library and the CRT: plain cdecl, pinned, clobbering the scratch registers.
static void (*volatile g_lib)(int);
const void *volatile g_escape;
volatile int g_sink;
#define ESC(p) (g_escape = (const void *)(p))
extern "C" {
BuddyRosterT *BuddyApiGetRoster(BuddyApiRefT *r, int n) { ESC(r); g_lib(n + 10); return (BuddyRosterT *)g_escape; }
BuddyRosterT *BuddyApiFind(BuddyApiRefT *r, const char *name) { ESC(r); g_lib((int)name); return (BuddyRosterT *)g_escape; }
int  BuddyRosterState(BuddyRosterT *e) { ESC(e); g_lib(12); return g_sink; }
int  BuddyRosterIsMuted(BuddyRosterT *e) { ESC(e); g_lib(13); return g_sink + 1; }
const char *TagFieldFind(const char *rec, const char *tag) { ESC(rec); ESC(tag); g_lib(15); return (const char *)g_escape; }
int  TagFieldGetString(const char *f, char *buf, int size, const char *d) { ESC(f); ESC(buf); ESC(d); g_lib(size); buf[0] = *d; return 0; }
int  _snprintf(char *buf, size_t n, const char *fmt, ...) { ESC(buf); ESC(fmt); g_lib((int)n); buf[0] = *fmt; return 0; }
int  _stricmp(const char *a, const char *b) { ESC(a); ESC(b); g_lib(16); return *a - *b; }
int  BuddyApiFindUser(BuddyApiRefT *r, const char *n, BuddyRequestCallbackT cb, void *u) { ESC(r); ESC(n); ESC(u); g_lib((int)cb); return g_sink; }
int  BuddyApiAskFriend(BuddyApiRefT *r, const char *n, BuddyRequestCallbackT cb, void *u) { ESC(r); ESC(n); ESC(u); g_lib((int)cb + 1); return g_sink; }
int  BuddyApiInviteToGame(BuddyApiRefT *r, const char *n, BuddyRequestCallbackT cb, void *u) { ESC(r); ESC(n); ESC(u); g_lib((int)cb + 2); return g_sink; }
int  BuddyApiRespond(BuddyApiRefT *r, const char *n, int a, BuddyRequestCallbackT cb, void *u) { ESC(r); ESC(n); ESC(u); g_lib((int)cb + a); return g_sink; }
int  BuddyApiRemoveFriend(BuddyApiRefT *r, const char *n, BuddyRequestCallbackT cb, void *u) { ESC(r); ESC(n); ESC(u); g_lib((int)cb + 3); return g_sink; }
int  BuddyApiUnmute(BuddyApiRefT *r, const char *n, BuddyRequestCallbackT cb, void *u) { ESC(r); ESC(n); ESC(u); g_lib((int)cb + 4); return g_sink; }
void BuddyApiClearMarks(BuddyApiRefT *r, const char *n, int f) { ESC(r); ESC(n); g_lib(f); }
int  BuddyApiRemove(BuddyApiRefT *r, const char *n) { ESC(r); ESC(n); g_lib(17); return g_sink; }
int  BuddyRosterJoinGame(BuddyRosterT *e, int a, int b) { ESC(e); g_lib(a + b); return g_sink; }
BuddyRosterMsgT *BuddyRosterGetMsg(BuddyRosterT *e, int i, int p) { ESC(e); g_lib(i + p); return (BuddyRosterMsgT *)g_escape; }
int  BuddyRosterMsgCount(BuddyRosterT *e) { ESC(e); g_lib(18); return g_sink; }
void BuddyRosterFreeMsg(BuddyRosterT *e, int i) { ESC(e); g_lib(i); }
int  BuddyRosterAskedUs(BuddyRosterT *e) { ESC(e); g_lib(19); return g_sink + 2; }
int  BuddyRosterIsAsked(BuddyRosterT *e) { ESC(e); g_lib(20); return g_sink + 3; }
int  BuddyRosterIsFriend(BuddyRosterT *e) { ESC(e); g_lib(21); return g_sink + 4; }
int  BuddyRosterIsTemp(BuddyRosterT *e) { ESC(e); g_lib(22); return g_sink + 5; }
unsigned BuddyRosterGetFlags(BuddyRosterT *e) { ESC(e); g_lib(23); return g_sink + 6; }
unsigned NetTimeZoneOffset() { g_lib(24); return g_sink + 7; }
int  TagFieldGetDate(const char *f, int *y, int *m, int *d, int *h, int *mi, int *s, unsigned now)
{ ESC(f); ESC(y); ESC(m); ESC(d); ESC(h); ESC(mi); ESC(s); g_lib(now); *y = *m = *d = *h = *mi = *s = g_sink; return 0; }
}
PIN_FUNC(BuddyApiGetRoster); PIN_FUNC(BuddyApiFind); PIN_FUNC(BuddyRosterState); PIN_FUNC(BuddyRosterIsMuted);
PIN_FUNC(TagFieldFind); PIN_FUNC(TagFieldGetString); PIN_FUNC(_snprintf); PIN_FUNC(_stricmp);
PIN_FUNC(BuddyApiFindUser); PIN_FUNC(BuddyApiAskFriend); PIN_FUNC(BuddyApiInviteToGame); PIN_FUNC(BuddyApiRespond);
PIN_FUNC(BuddyApiRemoveFriend); PIN_FUNC(BuddyApiUnmute); PIN_FUNC(BuddyApiClearMarks); PIN_FUNC(BuddyApiRemove);
PIN_FUNC(BuddyRosterJoinGame); PIN_FUNC(BuddyRosterGetMsg); PIN_FUNC(BuddyRosterMsgCount); PIN_FUNC(BuddyRosterFreeMsg);
PIN_FUNC(BuddyRosterAskedUs); PIN_FUNC(BuddyRosterIsAsked); PIN_FUNC(BuddyRosterIsFriend);
PIN_FUNC(BuddyRosterIsTemp); PIN_FUNC(BuddyRosterGetFlags); PIN_FUNC(NetTimeZoneOffset); PIN_FUNC(TagFieldGetDate);

// Callback addresses are taken by the library calls and by the front end.
void *volatile g_callbacks[] = { (void *)BuddySendCallback, (void *)BuddyMuteCallback, (void *)BuddyUnmuteCallback,
                                 (void *)BuddyCompareEntries };

#define g_buddyClient IN_OBJECT(g_netSession, 0x984c, CBuddyClient *)  // 0x57C1CC
static int (*volatile g_pick)();
static void Done(bool ok, void *user) { g_sink += ok; }
char *g_name;
char g_text[200], g_date[12];
bool g_flag;

extern "C" __declspec(dllexport) int HarnessRequests(char *name, void *user)
{
    int r = 0;
    switch (g_pick()) {
    case 0: r = g_buddyClient.FindUser(name, Done, user); break;       // 0x92C45
    case 1: r = g_buddyClient.RemoveFriend(name, Done, user); break;         // 0x94033
    case 2: r = g_buddyClient.RemoveBuddy(name, Done, user); break;    // 0x9400E
    case 3: r = g_buddyClient.Unmute(name, Done, user); break;       // 0x93FE7
    case 4: r = g_buddyClient.AskFriend(name, Done, user); break;          // 0x93712
    case 5: r = g_buddyClient.InviteToGame(name, Done, user); break;     // 0x93338
    case 6: r = g_buddyClient.Accept(name, Done, user); break;         // 0x93444
    case 7: r = g_buddyClient.Decline(name, Done, user); break;        // 0x933F5
    case 8: r = g_buddyClient.CancelInvite(name, Done, user); break;         // 0x93503
    }
    return r;
}

// 0x6C99B: `mov eax, edi; xor ebx, ebx; mov ecx, 0x57c1cc; call` with two buffers pushed.
extern "C" __declspec(dllexport) int HarnessMessage(char *buf)
{
    return g_buddyClient.GetMessage(g_name, 0, buf + 0x36, buf + 0xfe);
}

// 0x93FB4 / 0x93FC4: out flag in ESI.
extern "C" __declspec(dllexport) int HarnessQuery(bool *out)
{
    int r = g_buddyClient.IsTemp(g_name, out);
    r += g_buddyClient.IsFriend(g_name, out + 1);
    return r;
}

// 0xD4C37 etc.: client in EDI, results tested in AL.
extern "C" __declspec(dllexport) int HarnessHas()
{
    CBuddyClient *c = &g_buddyClient;
    g_pick();
    if (c->HasMessages())
        return 1;
    if (c->HasGameInvites())
        return 2;
    if (c->HasFriendRequests())
        return 3;
    return 0;
}
