// Stand-ins for the callees of COnlineScreen3ABF94::PollNameEntry (0x92B30), PollRosterList (0x92EA0) and
// PollBuddyPrompt (0x93F40); conventions from convprobe on the original.
#include "frontend/online/screens_C_vt_003ABF94.h"
#include "frontend/widgetmgr.h"
#include "cg1/buddyclient.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"

static void (*volatile g_plClob)();
static volatile int g_plSink[16];
static const void *volatile g_plEsc[8];

struct CPlPinned { void Touch(); };
void CPlPinned::Touch() { g_plSink[15] = (int)this; g_plClob(); }
typedef void (CPlPinned::*PFN_PlTouch)();
PFN_PlTouch volatile g_plPinTouch = &CPlPinned::Touch;

// 0xBC2F0 CB3BuddyDisplayComponent::Func_BC2F0: this=EAX, returns a bool; calls out.
bool CB3BuddyDisplayComponent::Func_BC2F0() { g_plSink[0] = (int)this; g_plClob(); return g_plSink[1] != 0; }
// 0xBBB10 CB3BuddyDisplayComponent::Release (slot 1, called directly): this=ECX, calls out.
void CB3BuddyDisplayComponent::Release() { ((CPlPinned *)this)->Touch(); g_plSink[2] = 1; }
// 0xD0120 CB3OnScreenKeyboardComponent::Func_D0120: this=ECX, value=EAX; calls out.
void CB3OnScreenKeyboardComponent::Func_D0120(int value) { g_plSink[3] = value; g_plSink[4] = (int)this; g_plClob(); }
// 0x94DD0 (the AddBuddy done callback; address taken, cdecl).
void LobbyAddDone(bool ok, COnlineScreen3ABF94 *screen) { g_plSink[7] = ok; g_plEsc[0] = screen; g_plClob(); }

extern "C" {
int BuddyApiRosterCount(BuddyApiRefT *r) { g_plEsc[1] = r; g_plClob(); return g_plSink[8]; }
void BuddyApiLogin(BuddyApiRefT *ref, const char *password, const char *locale)
{ g_plEsc[1] = ref; g_plEsc[2] = (void *)password; g_plEsc[3] = (void *)locale; g_plClob(); }
void BuddyApiPresence(BuddyApiRefT *ref, int state, int info, void *user, int flags)
{ g_plEsc[1] = ref; g_plEsc[4] = user; g_plSink[9] = state + info + flags; g_plClob(); }
int BuddyRosterIsInGame(BuddyRosterT *e) { g_plEsc[5] = e; g_plClob(); return g_plSink[10]; }
int BuddyRosterIsJoinable(BuddyRosterT *e) { g_plEsc[5] = e; g_plClob(); return g_plSink[6]; }  // esc333: own sink (was ICF-folded with BuddyRosterIsInGame)
int BuddyRosterIsPending(BuddyRosterT *e) { g_plEsc[5] = e; g_plSink[11] = 3; g_plClob(); return g_plSink[10]; }
int BuddyApiInvite(BuddyApiRefT *r, const char *n, BuddyRequestCallbackT cb, void *u)
{ g_plEsc[5] = n; g_plEsc[6] = u; g_plSink[10] = (int)r + 13 + (int)cb; g_plClob(); return g_plSink[10]; }
int BuddyApiAdd(BuddyApiRefT *r, const char *n, BuddyRequestCallbackT cb, void *u)
{ g_plEsc[5] = n; g_plEsc[6] = u; g_plSink[10] = (int)r + 17 + (int)cb; g_plClob(); return g_plSink[10]; }
void BuddyApiSetFlags(BuddyApiRefT *r, const char *n, int flags) { g_plEsc[5] = n; g_plSink[12] = (int)r + flags; g_plClob(); }
int BuddyApiRemove(BuddyApiRefT *r, const char *n) { g_plEsc[5] = n; g_plSink[12] = (int)r; g_plClob(); return g_plSink[10]; }
int __cdecl _stricmp(const char *a, const char *b) { g_plEsc[7] = (void *)a; g_plEsc[7] = (void *)b; g_plClob(); return *a - *b; }
}
PIN_FUNC(BuddyApiRosterCount);
PIN_FUNC(BuddyApiLogin);
PIN_FUNC(BuddyApiPresence);
PIN_FUNC(BuddyRosterIsInGame);
PIN_FUNC(BuddyRosterIsPending);
PIN_FUNC(BuddyRosterIsJoinable);
PIN_FUNC(BuddyApiInvite);
PIN_FUNC(BuddyApiAdd);
PIN_FUNC(BuddyApiSetFlags);
PIN_FUNC(BuddyApiRemove);
PIN_FUNC(_stricmp);
void BuddyInviteCallback(BuddyApiRefT *ref, int event, int error, void *user) { g_plClob(); g_plSink[13] = error; }
void BuddyAddCallback(BuddyApiRefT *ref, int event, int error, void *user) { g_plClob(); g_plSink[14] = error + 1; }

// The real bodies (src/cg1/online/online_007.cpp / online_008.cpp) over the stubbed library calls.
int CBuddyClient::GetBuddyFlag(const char *name, bool *out)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry == 0) {
        *out = false;
        return 5;
    }
    *out = BuddyRosterFlag(entry) == 1;
    return 0;
}
int CBuddyClient::IsInGame(const char *name, bool *out)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry == NULL) {
        *out = false;
        return 5;
    }
    *out = BuddyRosterIsInGame(entry) == 1;
    return 0;
}
int CBuddyClient::IsPending(const char *name, bool *out)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry == NULL) {
        *out = false;
        return 5;
    }
    *out = BuddyRosterIsPending(entry) == 1;
    return 0;
}
int CBuddyClient::AddBuddy(const char *name, BuddyDoneT done, void *user)
{
    m_addDone = done;
    m_addUser = user;
    return BuddyTranslateError(BuddyApiAdd(m_ref, name, BuddyAddCallback, this));
}
int CBuddyClient::Invite(const char *name, BuddyDoneT done, void *user)
{
    m_inviteDone = done;
    m_inviteUser = user;
    bool online;
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry == NULL)
        online = false;
    else
        online = BuddyRosterFlag(entry) == 1;
    bool inGame;
    entry = BuddyApiFind(m_ref, name);
    if (entry == NULL)
        inGame = false;
    else
        inGame = BuddyRosterIsInGame(entry) == 1;
    if (!online && !inGame)
        return BuddyTranslateError(BuddyApiInvite(m_ref, name, BuddyInviteCallback, this));
    return 5;
}
int CBuddyClient::RemoveBuddy(const char *name, BuddyDoneT done, void *user)
{
    m_inviteDone = done;
    m_inviteUser = user;
    bool inGame;
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry) {
        bool *out = &inGame;
        *out = BuddyRosterIsInGame(entry) == 1;
        if (inGame) {
            BuddyApiSetFlags(m_ref, name, 2);
            int result = BuddyTranslateError(BuddyApiRemove(m_ref, name));
            if (m_inviteDone) {
                m_inviteDone(result == 0, m_inviteUser);
                m_inviteDone = NULL;
                m_inviteUser = NULL;
            }
            return result;
        }
    }
    return 5;
}
int CBuddyClient::Uninvite(const char *name, BuddyDoneT done, void *user)
{
    m_inviteDone = done;
    m_inviteUser = user;
    bool online;
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry) {
        bool *out = &online;
        *out = BuddyRosterFlag(entry) == 1;
        if (online)
            return BuddyTranslateError(BuddyApiUninvite(m_ref, name, BuddyInviteCallback, this));
    }
    return 5;
}
// UnicodeToUtf8 (0x1B2B90, src=EAX, dst=ECX): the real body gives the real convention.
#include "../../../src/cg1/string/unicode.cpp"
