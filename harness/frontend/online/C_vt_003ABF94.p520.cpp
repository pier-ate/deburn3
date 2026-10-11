// Stand-ins for the callees of COnlineScreen3ABF94::Func_932B0 (0x932B0, the accept action); conventions
// from convprobe on the original.
#include "frontend/online/screens_C_vt_003ABF94.h"
#include "frontend/widgetmgr.h"
#include "net/netsession_min.h"
#include "cg1/lobbyclient.h"
#include "cg1/buddyclient.h"
#include "gamemodes/modetext.h"
#include "common/conv.h"
#include "common/pin.h"
class CBuddyList
{
public:
    int GetPresence(const char *name, const char **presence);
    int IsJoinable(const char *name, bool *joinable);
};

static void (*volatile g_p5Clob)();
static volatile int g_p5Sink[16];
static const void *volatile g_p5Esc[4];

// 0x1BBD20 CLobbyClient::QueryOnline (virtual slot 36, called directly): this=ECX, three stack args, ret 0xC.
void CLobbyClient::QueryOnline(const char *persona, int a, int b)
{
    g_p5Sink[0] = *persona + a + b;
    g_p5Clob();
}

// 0x1BE650 SendAction / 0x1BE6E0 Decline / 0x1BE710 Ignore / 0x1BE5E0 Block: this=EAX, done=ECX, user=EDX,
// name on the stack, ret 4. Each has its own sink (ICF).
int CBuddyClient::SendAction(const char *name, BuddyDoneT done, void *user)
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
int CBuddyClient::Ignore(const char *name, BuddyDoneT done, void *user)
{
    CONV_STACK(name);
    g_p5Sink[9] = (int)this;
    g_p5Sink[10] = (int)done;
    g_p5Sink[11] = (int)user;
    g_p5Esc[2] = name;
    g_p5Clob();
    return g_p5Sink[12];
}
int CBuddyClient::Block(const char *name, BuddyDoneT done, void *user)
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
int CBuddyClient::Accept(const char *name, BuddyDoneT done, void *user)
{
    CONV_STACK(done);
    CONV_STACK(user);
    g_p5Clob();
    g_p5Sink[1] = *name;
    g_p5Sink[2] = *(volatile int *)this;
    g_p5Clob();
    g_p5Sink[3] = name[1];
    g_p5Sink[4] = ((volatile int *)this)[1];
    return g_p5Sink[5];
}
// 0x1BE940 GetPresence / 0x1BE970 IsJoinable: name=EAX, this=ECX, out on the stack, ret 4.
int CBuddyList::GetPresence(const char *name, const char **presence)
{
    CONV_STACK(presence);
    g_p5Sink[6] = *name;
    g_p5Sink[7] = 1 << (int)this;
    *presence = (const char *)g_p5Sink[8];
    return g_p5Sink[9];
}
int CBuddyList::IsJoinable(const char *name, bool *joinable)
{
    CONV_STACK(joinable);
    g_p5Sink[10] = *name;
    g_p5Sink[11] = 3 << (int)this;
    *joinable = g_p5Sink[12] != 0;
    return g_p5Sink[13];
}
// 0xCBDE0 C_vt_003AB5A0::SetPrompt: this on the stack, prompt=ESI, text/style/flag on the stack, ret 0x10.
void C_vt_003AB5A0::SetPrompt(int prompt, const unsigned short *text, int style, bool flag)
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
    g_p5Sink[0] = 1 << (int)&name;
    g_p5Esc[0] = dst;
    g_p5Esc[1] = fmt;
    g_p5Clob();
}
