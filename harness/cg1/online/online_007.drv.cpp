// Harness driver for src/cg1/online/online_007.cpp.
#include <stdio.h>
#include <string.h>
#include "cg1/buddyclient.h"
#include "common/pin.h"

// EA's buddy library and the CRT: plain cdecl, pinned, clobbering the scratch registers.
static void (*volatile g_lib)(int);
const void *volatile g_escape;
#define ESC(p) (g_escape = (const void *)(p))
extern "C" {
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
BuddyRosterT *BuddyApiGetRoster(BuddyApiRefT *r, int n) { ESC(n); g_lib((int)r + 10); return (BuddyRosterT *)g_escape; }
BuddyRosterT *BuddyApiFind(BuddyApiRefT *r, const char *name) { g_lib((int)r + (int)name); return (BuddyRosterT *)g_escape; }
const char *BuddyRosterName(BuddyRosterT *e) { g_lib((int)e + 11); return (const char *)g_escape; }
int  BuddyRosterState(BuddyRosterT *e) { g_lib((int)e + 12); return (int)g_escape; }
int  BuddyRosterIsMuted(BuddyRosterT *e) { g_lib((int)e + 13); return (int)g_escape + 1; }
void BuddyApiLogin(BuddyApiRefT *r, const char *pw, const char *l) { ESC(pw); ESC(l); g_lib((int)r + 14); }
void BuddyApiPresence(BuddyApiRefT *r, int s, int i, void *u, int f) { ESC(u); g_lib((int)r + s + i + f); }
const char *TagFieldFind(const char *rec, const char *tag) { ESC(rec); ESC(tag); g_lib(15); return (const char *)g_escape; }
int  TagFieldGetNumber(const char *f, int d) { ESC(f); g_lib(d); return (int)g_escape; }
int  TagFieldGetString(const char *f, char *buf, int size, const char *d) { ESC(f); ESC(buf); ESC(d); g_lib(size); return 0; }
char *strncpy(char *dst, const char *src, size_t n) { ESC(dst); ESC(src); g_lib((int)n); return dst; }
int  _snprintf(char *buf, size_t n, const char *fmt, ...) { ESC(buf); ESC(fmt); g_lib((int)n); return 0; }
}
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
PIN_FUNC(BuddyApiGetRoster);
PIN_FUNC(BuddyApiFind);
PIN_FUNC(BuddyRosterName);
PIN_FUNC(BuddyRosterState);
PIN_FUNC(BuddyRosterIsMuted);
PIN_FUNC(BuddyApiLogin);
PIN_FUNC(BuddyApiPresence);
PIN_FUNC(TagFieldFind);
PIN_FUNC(TagFieldGetNumber);
PIN_FUNC(TagFieldGetString);
PIN_FUNC(strncpy);
PIN_FUNC(_snprintf);
extern const char kBuddyResource[] = "/XBL/BURNOUT-CONSOLE-2005";       // C_vt_003AC6F8.cpp
extern const char *const g_buddyLocales[12] = {
    "en", "en", "ja", "de", "fr", "es", "it", "ko", "en", "pt", "nl", "sv",
};
void NullFunction() {}                  // 0x20CD0
int BuddyCompareEntries(BuddyApiRefT *, void *, const char *a, const char *b) { ASM_OPAQUE(); return (int)a - (int)b; }

// online_008 0x1BE3A0: EA error code (EAX) -> game error; a leaf that only touches EAX.
int BuddyTranslateError(int code)
{
    switch (code) {
    case 0:   return 0;
    case -1:  return 1;
    case -2:  return 2;
    case -3:  return 3;
    case -4:  return 4;
    case -5:  return 5;
    case -10: return 6;
    case -11: return 7;
    default:  return 0x12;
    }
}

CBuddyClient g_buddy;           // 0x57C1CC
char  g_persona[0x20];
char  g_account[0x40];
char  g_out[0x20];
int   g_result;
int   g_state;
bool  g_flag;

extern "C" __declspec(dllexport) void HarnessEntry(int which, const char *a, const char *b, char c)
{
    switch (which) {
    case 0: g_buddy.SetLogin(a, b, g_buddyLocales[c]); break;          // 0x6D93A
    case 1: g_buddy.Create(a, b, g_buddyLocales[c], c); break;          // 0x96477
    case 2: g_buddy.Destroy(); break;                                   // 0xFE609
    case 3: g_result = g_buddy.Connect(g_account, "", (int)a, c); break; // 0x923AA
    case 4: g_result = g_buddy.GetBuddyName((int)a, g_out); break;           // 0xB0BC5
    case 5: if (g_buddy.GetBuddyState((const char *)c, &g_state) == 0) g_result = g_state; break;   // 0x95640
    case 6: if (g_buddy.IsMuted((const char *)c, &g_flag) == 0) g_result = g_flag; break;      // 0x93FA4
    }
}
