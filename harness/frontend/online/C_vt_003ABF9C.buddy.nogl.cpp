// Non-LTCG stand-in for BuddyApiRosterCount (0x2115F0): opaque, pointer escapes.
struct BuddyApiRefT;
static void (*volatile g_b9cFp)();
static const void *volatile g_b9cEsc[2];
static volatile int g_b9cR;
extern "C" int BuddyApiRosterCount(BuddyApiRefT *r) { g_b9cEsc[0] = r; g_b9cFp(); return g_b9cR; }
