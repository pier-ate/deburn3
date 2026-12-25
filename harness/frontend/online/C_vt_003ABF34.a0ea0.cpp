// Stand-ins for the callees of 0xA0EA0 UpdateBuddyDetailsPageMode (p458_fe): CBuddyClient::AskFriend (real body over a
// stubbed library call), CB3OnScreenKeyboardComponent::Func_D0120 and the buddy callback whose address is stored.
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "cg1/buddyclient.h"
#include "common/pin.h"
#include "core/conv.h"

static void (*volatile g_a0eClob)();
static const void *volatile g_a0eEsc;
static volatile int g_a0eSink[4];

// 0x1BE5E0 CBuddyClient::AskFriend: the real body (src/cg1/online/online_008.cpp) over a stubbed library call.
extern "C" int BuddyApiAskFriend(BuddyApiRefT *r, const char *n, BuddyRequestCallbackT cb, void *u)
{ g_a0eEsc = n; g_a0eEsc = u; g_a0eSink[0] = (int)r + (int)cb; g_a0eClob(); return g_a0eSink[0]; }
PIN_FUNC(BuddyApiAskFriend);
int CBuddyClient::AskFriend(const char *name, BuddyDoneT done, void *user)
{
    m_blockDone = done;
    m_blockUser = user;
    return BuddyTranslateError(BuddyApiAskFriend(m_ref, name, BuddyBlockCallback, this));
}
// 0x1BE610 BuddyBlockCallback (cdecl, address stored).
void BuddyBlockCallback(BuddyApiRefT *ref, int event, int error, void *user) { g_a0eClob(); g_a0eSink[3] = error; }
// 0xD0120 CB3OnScreenKeyboardComponent::Func_D0120: this=ECX, value=EAX; calls out.
void CB3OnScreenKeyboardComponent::Func_D0120(int value) { g_a0eSink[1] = value; g_a0eSink[2] = (int)this; g_a0eClob(); }
// 0xADF10 PromptCallbackA (cdecl, address stored).
void PromptCallbackA(char flag, void *user) { g_a0eClob(); g_a0eSink[3] = flag; }
