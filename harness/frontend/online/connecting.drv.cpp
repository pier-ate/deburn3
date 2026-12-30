// Harness driver for src/frontend/online/connecting.cpp.
#include "core/inobject.h"
#include "frontend/online/connecting.h"
#define FE_STANDIN_PLAY
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#define ONL_WIDGETS
#define ONL_ALIGNED_CALLEE
#define ONL_LOBBY
#define ONL_WIDGETMGR
#define ONL_SETTEXT_CAD00
#define ONL_BUDDY
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"
#include "common/align.h"
#include "render/graphicsmgr.h"
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
static volatile float g_onlF[16];
static volatile int g_xblA, g_xblB, g_xblC;
static void *volatile g_xblEsc4[4];

void CB3OnlineConnectingPage::Release() {}
// w56b: 0x96520 PollStartNetwork is the src body now (its this=EBX comes from the 0x1B7A40 stand-in below taking link in
// EDI); the old this=EBX stand-in is gone.
#define g_audioTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200
static float *volatile g_xblEscAudio = &g_audioTime;
// 0x1C68C0 CFeSpritePool::Free: mem=EAX, layer=ECX, this on the stack (ret 4); the FeFree body.
void CFeSpritePool::Free(int layer, void *mem)
{
    CONV_STACK_THIS();
    CFeBlock *block = (CFeBlock *)mem - 1;
    CFeBlockList *list = &(*(CFeHeapLayer **)((char *)this + 0x2C))[layer].blocks;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    list->heap->freeList = block;
}
// 0xCA090 SetHelp: this=EAX, help=EBX, width=XMM0, list and b on the stack.
bool CB3HelpBarComponent::SetHelp(const CFeHelpText *help, float width, CFeListPos *list, bool b)
{
    ALIGN_NEED();
    CONV_STACK(list);
    CONV_STACK(b);
    g_onlF[11] = width;
    g_onlSink[13] = (int)this + m_layer;
    int x = g_xblC + 1;
    int y = g_xblC + 2;
    g_onlClob();
    g_onlSink[15] = x + (int)list + b;
    g_onlSink[16] = y + (int)help->text;
    g_onlClob();
    g_onlSink[17] = x + y + (int)help;
    return true;
}
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
void *volatile g_xblEscape2[] = { &g_singleHelp };
// 0x1BA970 CLobbyClient::ConnectToServer: this=ECX, two stack arguments, ret 8; calls out.
int CLobbyClient::ConnectToServer(const char *name, int port)
{
    CONV_STACK(name);
    CONV_STACK(port);
    g_onlEsc3[5] = (void *)name;
    g_onlSink[5] = port + m_loginState;
    g_onlClob();
    return g_onlSink[5];
}
// 0x1BDA80 CBuddyClient::Create: this=ESI, four stack arguments, ret 0x10; calls out.
bool CBuddyClient::Create(const char *user, const char *password, const char *locale, int language)
{
    CONV_STACK(user);
    CONV_STACK(password);
    CONV_STACK(locale);
    CONV_STACK(language);
    g_xblEsc4[0] = (void *)user; g_xblEsc4[1] = (void *)password; g_xblEsc4[2] = (void *)locale;
    *(char *)&g_onlSink[6] = (char)language;   // esc151: a byte store, as the real body (`mov [esi+0x122],al`)
    g_onlClob();
    g_onlSink[7] = ((int *)this)[0];
    g_onlClob();
    g_onlSink[8] = ((int *)this)[1];
    return true;
}
int g_netClock;
extern "C" char g_xnetLinkStorage[0x100];
char g_xnetLinkStorage[0x100];
#pragma comment(linker, "/alternatename:?g_xnetLink@@3VCXNetLink@@A=_g_xnetLinkStorage")
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_netClock
// esc329: re-escaped g_fe_57BC38, g_netConnecting (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// f38y: the link's m_10 / m_14 (0x57BC38 / 0x57BC3C, once separate g_fe_ names) are read through g_xnetLink, whose
// address the 0x1B7A40 stand-in keeps.
void *volatile g_xblEscape[] = { &g_netConnecting };
extern "C" void NetConnIdle() { g_onlClob(); }
PIN_FUNC(NetConnIdle);
// 0x1B9480 CLobbyClient::Prepare: this=ECX, six stack arguments, ret 0x18; calls out.
bool CLobbyClient::Prepare(int port, void (*cbA)(void *), void *userA, void (*cbB)(void *),
                               void *userB, int language)
{
    CONV_STACK(port); CONV_STACK(cbA); CONV_STACK(userA); CONV_STACK(cbB); CONV_STACK(userB);
    CONV_STACK(language);
    OnlFast((int)this, port);                   // first fastcall argument: this homed in ECX as the game's
    g_onlSink[1] = port + language;
    g_onlEsc3[0] = (void *)cbA; g_onlEsc3[1] = userA; g_onlEsc3[2] = (void *)cbB; g_onlEsc3[3] = userB;
    g_onlClob();
    return g_onlSink[1] != 0;
}
// 0xFC5D0 CNetSession::Prepare: this=EAX, a on the stack, ret 4; returns AL.
bool CNetSession::Prepare(int a)
{
    CONV_STACK(a);
    bool r = m_active && a == m_numPlayers;     // this read before the call: this=EAX as the game's
    g_onlClob();
    return r;
}
// A callee that takes the session in ESI (kept, read twice after its call), as the game's 0xFBF50 does.
static __declspec(noinline) void XblSessionKeep(CNetSession *s)
{
    g_onlClob();
    g_onlSink[7] = s->m_numPlayers;
    g_onlSink[8] = s->m_active;
}
// 0x1B7A40 CNetSession::PrepareManager: this=EAX, a=ECX, link=EDI, b and time on the stack, ret 8.
// f38y: declared (link, a, b, time): the caller then loads ECX before EDI as the game does (right to left).
bool CNetSession::PrepareManager(CXNetLink *link, int a, int b, float time)
{
    CONV_STACK(b);
    CONV_STACK(time);
    g_onlSink[2] = a + m_numPlayers;
    g_onlEsc3[5] = link;
    g_onlClob();
    g_onlEsc3[4] = link;                // link live across the call (EDI), this copied to ESI as the game's
    g_onlSink[3] = m_numPlayers + b;
    g_onlClob();
    g_onlSink[4] = m_numPlayers + (int)time + m_active;
    g_onlClob();
    XblSessionKeep(this);               // this also passed to a callee that takes it in ESI: arrives in EAX, copied to ESI
    g_onlSink[5] = m_numPlayers;
    return m_active;
}
void NetSessionLobbyCallbackA(void *session) { g_onlSink[26] = (int)session; g_onlClob(); }
void NetSessionLobbyCallbackB(void *session) { g_onlSink[27] = (int)session; g_onlClob(); }
void *volatile g_xblPinCb[] = { (void *)NetSessionLobbyCallbackA, (void *)NetSessionLobbyCallbackB };
CB3OnlineConnectingPage g_screen6840;

#include "common/align.h"
static __declspec(noinline) void ActivateCaller()
{
    ALIGN_PROVIDER();
    g_screen6840.ActivateConnecting();
    g_screen6840.Activate();
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CScreen *s = &g_screen6840;
    s->Update();
    ActivateCaller();
}
