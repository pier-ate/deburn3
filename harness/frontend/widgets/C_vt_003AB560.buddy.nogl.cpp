// Non-LTCG stand-ins (buddy library 0x2115C0/0x2115F0/0x211310 and CRT strncpy 0x243880) for
// src/frontend/widgets/C_vt_003AB560.cpp: opaque to the caller, pointers escape.
struct BuddyApiRefT; struct BuddyRosterT;
static void (*volatile g_b560Fp)();
static const void *volatile g_b560Esc[8];
static volatile int g_b560R;
extern "C" {
BuddyRosterT *BuddyApiGetRoster(BuddyApiRefT *r, int n) { g_b560Esc[0] = r; g_b560R = n; g_b560Fp(); return (BuddyRosterT *)g_b560Esc[1]; }
int BuddyApiRosterCount(BuddyApiRefT *r) { g_b560Esc[2] = r; g_b560Fp(); return g_b560R; }
const char *BuddyRosterName(BuddyRosterT *e) { g_b560Esc[3] = e; g_b560Fp(); return (const char *)g_b560Esc[4]; }
BuddyRosterT *BuddyApiFind(BuddyApiRefT *r, const char *n) { g_b560Esc[0] = r; g_b560Esc[7] = n; g_b560Fp(); return (BuddyRosterT *)g_b560Esc[1]; }
// Distinct bodies (the value each one returns differs), so the linker's identical-code folding keeps them apart.
int BuddyRosterState(BuddyRosterT *e) { g_b560Esc[3] = e; g_b560Fp(); return g_b560R; }
int BuddyRosterFlag(BuddyRosterT *e) { g_b560Esc[3] = e; g_b560Fp(); return g_b560R + 1; }
int BuddyRosterMsgCount(BuddyRosterT *e) { g_b560Esc[3] = e; g_b560Fp(); return g_b560R + 2; }
int BuddyRosterIsInvited(BuddyRosterT *e) { g_b560Esc[3] = e; g_b560Fp(); return g_b560R + 3; }
int BuddyRosterIsBlocked(BuddyRosterT *e) { g_b560Esc[3] = e; g_b560Fp(); return g_b560R + 4; }
int BuddyRosterIsInGame(BuddyRosterT *e) { g_b560Esc[3] = e; g_b560Fp(); return g_b560R + 5; }
unsigned BuddyRosterClearFlags(BuddyRosterT *e) { g_b560Esc[3] = e; g_b560Fp(); return (unsigned)g_b560R + 6; }
int BuddyRosterHasMessage(BuddyRosterT *e) { g_b560Esc[3] = e; g_b560Fp(); return g_b560R + 7; }
void BuddyRosterStatusText(BuddyRosterT *e, char *out) { g_b560Esc[3] = e; g_b560Esc[6] = out; g_b560Fp(); out[0] = (char)g_b560R; }
}
extern "C" char *__cdecl strncpy(char *dst, const char *src, unsigned int n)
{
    g_b560Esc[5] = dst;
    g_b560Esc[6] = src;
    g_b560R = (int)n;
    g_b560Fp();
    return dst;
}
