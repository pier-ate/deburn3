// Stand-ins for 0xA84A0 (online_004): EA's buddy roster queries (non-LTCG cdecl, one pointer arg).
#include "frontend/online/screens_online_004.h"
#include "cg1/buddyclient.h"
#include "common/pin.h"
static void (*volatile g_a84Clob)();
static volatile int g_a84Sink[8];
static const void *volatile g_a84Esc;
extern "C" {
int BuddyRosterIsPending(BuddyRosterT *e) { g_a84Esc = e; g_a84Sink[3] = 1; g_a84Clob(); return g_a84Sink[0]; }
int BuddyRosterFlag(BuddyRosterT *e) { g_a84Esc = e; g_a84Sink[3] = 2; g_a84Clob(); return g_a84Sink[1]; }
int BuddyRosterIsInvited(BuddyRosterT *e) { g_a84Esc = e; g_a84Sink[3] = 3; g_a84Clob(); return g_a84Sink[2]; }
int BuddyRosterIsBlocked(BuddyRosterT *e) { g_a84Esc = e; g_a84Sink[3] = 4; g_a84Clob(); return g_a84Sink[4]; }
}
PIN_FUNC(BuddyRosterIsPending);
PIN_FUNC(BuddyRosterFlag);
PIN_FUNC(BuddyRosterIsInvited);
PIN_FUNC(BuddyRosterIsBlocked);
