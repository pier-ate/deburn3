// Stand-ins for the callees of CB3OnlineBuddiesMenuPage::RunMenuEntry (0x932B0, the accept action); conventions
// from convprobe on the original.
#include "frontend/online/friendslist.h"
#include "frontend/widgetmgr.h"
#include "net/netsession.h"
#include "cg1/lobbyclient.h"
#include "cg1/buddyclient.h"
#include "gamemodes/modetext.h"
#include "common/conv.h"
#include "common/pin.h"
class CBuddyList
{
public:
    int GetPresence(const char *name, const char **presence);
    int PlaysSameGame(const char *name, bool *joinable);
};

static void (*volatile g_p5Clob)();
static volatile int g_p5Sink[16];
static const void *volatile g_p5Esc[4];

// 0x1BBD20 CLobbyClient::GetRoomUserIn (virtual slot 36, called directly): this=ECX, three stack args, ret 0xC.
// esc357: this used (the real body tests m_lobby first and stores fields after the send); it was unused.
void CLobbyClient::GetRoomUserIn(const char *persona, int a, int b)
{
    if (((int *)this)[1]) {
        g_p5Sink[0] = *persona + a + b;
        g_p5Clob();
        ((char *)this)[8] = 1;
    }
}

// 0x1BE650 InviteToGame / 0x1BE6E0 Decline / 0x1BE710 CancelInvite / 0x1BE5E0 AskFriend: this=EAX, done=ECX, user=EDX,
// name on the stack, ret 4. Each has its own sink (ICF).
int CBuddyClient::InviteToGame(const char *name, BuddyDoneT done, void *user)
{
    CONV_STACK(name);
    g_p5Sink[1] = (int)this;
    g_p5Sink[2] = (int)done;
    g_p5Sink[3] = (int)user;
    g_p5Esc[0] = name;
    g_p5Clob();
    return g_p5Sink[4];
}
int CBuddyClient::Decline(const char *name, BuddyDoneT done, void *user)
{
    CONV_STACK(name);
    g_p5Sink[5] = (int)this;
    g_p5Sink[6] = (int)done;
    g_p5Sink[7] = (int)user;
    g_p5Esc[1] = name;
    g_p5Clob();
    return g_p5Sink[8];
}
int CBuddyClient::CancelInvite(const char *name, BuddyDoneT done, void *user)
{
    CONV_STACK(name);
    g_p5Sink[9] = (int)this;
    g_p5Sink[10] = (int)done;
    g_p5Sink[11] = (int)user;
    g_p5Esc[2] = name;
    g_p5Clob();
    return g_p5Sink[12];
}
int CBuddyClient::AskFriend(const char *name, BuddyDoneT done, void *user)
{
    CONV_STACK(name);
    g_p5Sink[13] = (int)this;
    g_p5Sink[14] = (int)done;
    g_p5Sink[15] = (int)user;
    g_p5Esc[3] = name;
    g_p5Clob();
    return g_p5Sink[0];
}
// 0x1BE680 Accept: this=ESI, name=EBX, done and user on the stack, ret 8.
// esc357: the real body (online/buddyclient.cpp) over library stand-ins; the sink form had this=ESI, name=EDI.
int BuddyApiRespond(BuddyApiRefT *ref, const char *name, int answer, BuddyRequestCallbackT cb, void *user)
{
    g_p5Esc[0] = name; g_p5Esc[1] = (const void *)cb; g_p5Esc[2] = user; g_p5Sink[1] = (int)ref + answer;
    g_p5Clob();
    return g_p5Sink[2];
}
int BuddyRosterJoinGame(BuddyRosterT *entry, int a, int b) { g_p5Esc[3] = entry; g_p5Sink[3] = a + b; g_p5Clob(); return g_p5Sink[4]; }
void BuddyRespondCallback(BuddyApiRefT *ref, int event, int error, void *user) { g_p5Clob(); g_p5Sink[5] = error; }
PIN_FUNC(BuddyApiRespond);
PIN_FUNC(BuddyRosterJoinGame);
PIN_FUNC(BuddyRespondCallback);
int CBuddyClient::Accept(const char *name, BuddyDoneT done, void *user)
{
    BuddyRosterT *entry = BuddyApiFind(m_ref, name);
    if (entry == NULL)
        return 5;
    m_respondDone = done;
    m_respondUser = user;
    BuddyApiRespond(m_ref, name, 0, BuddyRespondCallback, this);
    return BuddyTranslateError(BuddyRosterJoinGame(entry, 0, 0));
}
// 0x1BE940 GetPresence / 0x1BE970 PlaysSameGame: name=EAX, this=ECX, out on the stack, ret 4.
// esc357: the game body's shape (networkheadset.cpp: find through this+0x118 first, then the getter); the sink
// form (1 << this) had this on the stack, ret 8.
static const char *P5BuddyPresence(void *b) { g_p5Esc[0] = b; g_p5Clob(); return (const char *)g_p5Sink[8]; }
static int P5BuddyJoinable(void *b) { g_p5Esc[1] = b; g_p5Clob(); return g_p5Sink[12]; }
PIN_FUNC(P5BuddyPresence);
PIN_FUNC(P5BuddyJoinable);
int CBuddyList::GetPresence(const char *name, const char **presence)
{
    BuddyRosterT *buddy = BuddyApiFind(*(BuddyApiRefT **)((char *)this + 0x118), name);
    if (buddy == 0)
        return 5;
    *presence = P5BuddyPresence(buddy);
    return 0;
}
int CBuddyList::PlaysSameGame(const char *name, bool *joinable)
{
    BuddyRosterT *buddy = BuddyApiFind(*(BuddyApiRefT **)((char *)this + 0x118), name);
    if (buddy == 0)
        return 5;
    *joinable = P5BuddyJoinable(buddy) != 0;
    return 0;
}
// 0xCBDE0 CB3MessageBoxComponent::SetPrompt: this on the stack, prompt=ESI, text/style/flag on the stack, ret 0x10.
void CB3MessageBoxComponent::SetPrompt(int prompt, const unsigned short *text, int style, bool flag)
{
    CONV_STACK_THIS();
    CONV_STACK(text);
    CONV_STACK(style);
    CONV_STACK(flag);
    g_p5Clob();
    g_p5Sink[14] = prompt;
    g_p5Clob();
    g_p5Sink[15] = prompt;
    g_p5Esc[2] = text;
}
// 0x2C080 FormatWithText: name=ECX, dst and fmt on the stack, cdecl.
void FormatWithText(const CUtf8Text &name, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_p5Sink[0] = 1 << (int)name.text;      // k2o: the text, not &name, which let the caller's name escape (0x932B0 6 -> 0)
    g_p5Esc[0] = dst;
    g_p5Esc[1] = fmt;
    g_p5Clob();
}
