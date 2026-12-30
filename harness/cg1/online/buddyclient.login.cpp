// The callers of the buddy client's creation and login (0x1BD9D0-0x1BDEF0) and the stand-ins only they need.
#include <string.h>
#include "cg1/buddyclient.h"
#include "common/pin.h"

static void (*volatile g_lib)(int);
static const void *volatile g_escape;
#define ESC(p) (g_escape = (const void *)(p))
extern "C" {
char *strncpy(char *d, const char *s, size_t n) { ESC(d); ESC(s); g_lib((int)n); d[0] = *s; return d; }
int  TagFieldGetNumber(const char *field, int defval) { g_lib(14); return *field + defval; }
BuddyApiRefT *BuddyApiCreate(const char *p, const char *v) { ESC(p); ESC(v); g_lib(1); return (BuddyApiRefT *)g_escape; }
void BuddyApiSetDebug(BuddyApiRefT *r, int l, void (*cb)()) { g_lib((int)r + l + (int)cb); }
int  BuddyApiSetStateCallback(BuddyApiRefT *r, BuddyStateCallbackT cb, void *u) { ESC(u); g_lib((int)r + (int)cb + 2); return 0; }
int  BuddyApiSetMsgCallback(BuddyApiRefT *r, BuddyMsgCallbackT cb, void *u) { ESC(u); g_lib((int)r + (int)cb + 3); return 0; }
int  BuddyApiSetEventCallback(BuddyApiRefT *r, BuddyEventCallbackT cb, void *u) { ESC(u); g_lib((int)r + (int)cb + 4); return 0; }
int  BuddyApiSetRosterCallback(BuddyApiRefT *r, void (*cb)(), void *u) { ESC(u); g_lib((int)r + (int)cb + 5); return 0; }
void BuddyApiSetSort(BuddyApiRefT *r, BuddySortT cmp) { g_lib((int)r + (int)cmp + 6); }
void BuddyApiDisconnect(BuddyApiRefT *r) { g_lib((int)r + 7); }
void BuddyApiFlush(BuddyApiRefT *r) { g_lib((int)r + 8); }
void BuddyApiDestroy(BuddyApiRefT *r) { g_lib((int)r + 9); }
void BuddyApiSetProduct(BuddyApiRefT *r, const char *t, int sku, const char *l) { ESC(t); ESC(l); g_lib((int)r + sku); }
int  BuddyApiConnect(BuddyApiRefT *r, int a, int p, const char *u, const char *path) { ESC(u); ESC(path); g_lib((int)r + a + p); return a; }
const char *BuddyRosterName(BuddyRosterT *e) { g_lib((int)e + 11); return (const char *)g_escape; }
void BuddyRosterStatusText(BuddyRosterT *e, char *out) { ESC(out); g_lib((int)e); }
void BuddyApiPresenceDiff(BuddyApiRefT *r, const char *pw, const char *l) { ESC(pw); ESC(l); g_lib((int)r + 14); }
void BuddyApiPresence(BuddyApiRefT *r, int s, int i, void *u, int f) { ESC(u); g_lib((int)r + s + i + f); }
}
PIN_FUNC(strncpy);
PIN_FUNC(TagFieldGetNumber);
PIN_FUNC(BuddyApiCreate);
PIN_FUNC(BuddyApiSetDebug);
PIN_FUNC(BuddyApiSetStateCallback);
PIN_FUNC(BuddyApiSetMsgCallback);
PIN_FUNC(BuddyApiSetEventCallback);
PIN_FUNC(BuddyApiSetRosterCallback);
PIN_FUNC(BuddyApiSetSort);
PIN_FUNC(BuddyApiDisconnect);
PIN_FUNC(BuddyApiFlush);
PIN_FUNC(BuddyApiDestroy);
PIN_FUNC(BuddyApiSetProduct);
PIN_FUNC(BuddyApiConnect);
PIN_FUNC(BuddyRosterName);
PIN_FUNC(BuddyApiPresenceDiff);
PIN_FUNC(BuddyApiPresence);
void NullFunction() {}                  // 0x20CD0

CBuddyClient g_buddy;           // 0x57C1CC
char  g_account[0x40];
char  g_out[0x20];
int   g_result;
int   g_state;
bool  g_muted;
extern const char *const g_buddyLocales[12];

extern "C" __declspec(dllexport) void HarnessLogin(int which, const char *a, const char *b, char c)
{
    switch (which) {
    case 0: g_buddy.SetStatusTexts(a, b, g_buddyLocales[c]); break;          // 0x6D93A
    case 1: g_buddy.Create(a, b, g_buddyLocales[c], c); break;          // 0x96477
    case 2: g_buddy.Destroy(); break;                                   // 0xFE609
    case 3: g_result = g_buddy.Connect(g_account, "", (int)a, c); break; // 0x923AA
    case 4: g_result = g_buddy.GetBuddyName((int)a, g_out); break;           // 0xB0BC5
    case 5: if (g_buddy.GetBuddyState((const char *)c, &g_state) == 0) g_result = g_state; break;   // 0x95640
    case 6: if (g_buddy.IsMuted((const char *)c, &g_muted) == 0) g_result = g_muted; break;      // 0x93FA4
    }
}
