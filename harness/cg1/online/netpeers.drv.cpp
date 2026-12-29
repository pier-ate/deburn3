// Harness driver for src/cg1/online/netpeers.cpp.
#include <string.h>
#include "net/netsession.h"
#include "cg1/netpeers.h"
#include "cg1/netclock.h"
#include "common/pin.h"
#include "core/conv.h"

static void (*volatile g_clob)();
static const void *volatile g_escape;
static volatile int g_sink[8];
#define ESC(p) (g_escape = (const void *)(p))

// g_netSession (0x572980) as raw storage: CLobbyClient is polymorphic.
extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
void *volatile harness_escape[] = { g_netSessionStorage };

// CRT (non-LTCG).
extern "C" char *strncpy(char *d, const char *s, size_t n) { ESC(d); ESC(s); g_clob(); d[0] = *s; return d; }
PIN_FUNC(strncpy);
void ReceiveAckOrNack(CNetPlayer *player, CNetMsgHeader *msg);

// 0x992EF / 0x9DB0B: `mov ecx, 0x572980; call; cmp eax,-1; jle`.
extern "C" __declspec(dllexport) int HarnessFreeSlot()
{
    int s = g_netSession.FindFreeSlot();
    if (s > -1)
        return s;
    return 0;
}
// 0x2A536 ...: `mov edi, 0x572980; call` with the id in EBX.
extern "C" __declspec(dllexport) int HarnessFindPlayer(int id)
{
    CNetPlayer *p = g_netSession.FindPlayer(id);
    if (!p)
        return 0;
    g_clob();
    return p->id + id;
}
// 0x9FA42 / 0x1009A9: `mov edi,id; mov ecx, 0x572980; call`.
extern "C" __declspec(dllexport) int HarnessFindPlayerSlot(int id)
{
    g_clob();
    int s = g_netSession.FindPlayerSlot(id);
    g_sink[3] = id;
    return s;
}
// 0x1B6A61 / 0x1B6D22: `mov eax, esi; call`.
extern "C" __declspec(dllexport) int HarnessResetAll(SPeerTable *t, int v)
{
    g_clob();
    t->ResetFinaliseNATDataVariables();
    g_sink[4] = v;
    return ((int *)t)[0x524 / 4];
}
// 0x1B8064: `lea edx,[edi+0x4e0]` (table), value in ESI, id in EDI.
extern "C" __declspec(dllexport) void HarnessSetValue(char *obj, int id, int value)
{
    g_clob();
    SetPeerPort((SPeerTable *)(obj + 0x4e0), id, value);
    g_sink[5] = id + value;
}
PIN_FUNC(NATTestConnectionMessageArrivedCallback);
// 0x102447: `mov esi,[ebp+8]; mov edi,8; call`.
extern "C" __declspec(dllexport) void HarnessMsgSlot(CNetPlayer *p, int value)
{
    g_clob();
    p->UpdateSendMessageLength(8, value);
}
// 0xFC9DC: `push esi; call` (this on the stack).
extern "C" __declspec(dllexport) void HarnessPumpPlayers()
{
    g_netSession.SendMessages();
}
// 0xFFF0C: this=ESI, owner=EAX, the stack argument stored afterwards.
extern "C" __declspec(dllexport) void HarnessPlayerReset(CNetPlayer *p, int owner, int arg)
{
    p->Reset(owner);
    ((int *)p)[0x1654 / 4] = arg;
}

// 0x1B7A8D: `lea ecx,[esi+0x4e0]; mov eax,edi; push [esp+0xc]; push esi; call`.
extern "C" __declspec(dllexport) int HarnessAttach(char *obj, CXNetLink *link, int b)
{
    CNATDataManager *l = (CNATDataManager *)(obj + 0x4e0);
    l->Prepare(link, (CNetSession *)obj, b);
    g_clob();
    return g_sink[6];
}
// 0xFCA59: `lea esi,[edi+0x4e0]; call; test al,al`.
extern "C" __declspec(dllexport) int HarnessClose(char *obj)
{
    CNATDataManager *l = (CNATDataManager *)(obj + 0x4e0);
    return l->Release() ? 1 : 0;
}
// 0x1B80AA: `mov ebx,ebp; mov esi,eax; call`.
extern "C" __declspec(dllexport) void HarnessDispatch(CNetMsgHeader *msg, CNetPlayer *p)
{
    ReceiveAckOrNack(p, msg);
}
// 0x1024AF: `mov edi,this; call`.
extern "C" __declspec(dllexport) void HarnessPlayerClear(CNetPlayer *p)
{
    p->UnRegisterAllMessages();
}

// ---- p83_cg1 additions ----
// 0x1B7450 (send hook; address stored in the link) and the CNetSession::ResetMessages callee (this=ESI).
void CNetSession::ResetMessages() { g_clob(); g_sink[0] = m_numPlayers; g_sink[7] = m_managerStep; }
// 0x1B7240: player=EAX, id=ECX (tail-jumped from 0x1B88F0).
PIN_FUNC(NATTestConnectionMessageDeliveredCallback);
SNetMsgPair g_pairA;
void *volatile harness_escape_p83[] = { &g_pairA };
// 0x966A2: `mov edx,[g_audioTime]; push edx; push 0; mov ecx,0x102B50; mov edi,link; mov eax,session; call`.
extern "C" __declspec(dllexport) int HarnessStartLink(CXNetLink *link, float t)
{
    return g_netSession.PrepareManager(link, 0x102B50, 0, t);
}
// 0x1B6F41 (inside CNetPlayer::SendMessages): eax=index, edx=session, id pushed.
extern "C" __declspec(dllexport) int HarnessStale(int index, CNetSession *s, int id)
{
    return NetPeerStampStale(index, s, id);
}
// 0xFCBB0 / 0xFCDD0: `mov eax, 0x5a3690; call`.
extern "C" __declspec(dllexport) void HarnessPairDrop()
{
    g_pairA.Unregister();
}
// 0xFCB7E: `mov eax, ebp; call`.
extern "C" __declspec(dllexport) void HarnessSessionClear(CNetSession *s)
{
    s->DestructManager();
}

// 0x6D16E / 0x99082 / 0x9D552 / 0x9DC1F: `mov ecx, 0x572980; call`.
extern "C" __declspec(dllexport) void HarnessResetOut()
{
    g_netSession.ClearBufferedMessages();
}
// 0x1B8036 / 0x1B7FB4: msg=ECX, session=EBX, addr and port pushed.
extern "C" __declspec(dllexport) void HarnessSessionEcho(CNetSession *s, CNetMsgHeader *msg, DWORD addr, DWORD port, int which)
{
    if (which)
        s->ThrowAwayMessage(msg, addr, port);
    else
        s->AcceptMessage(msg, addr, port);
}
// 0x1B7F8E: `push edi; mov eax, ebp; call; test al, al`.
extern "C" __declspec(dllexport) int HarnessAckOut(CNetSession *s, CNetMsgHeader *msg)
{
    g_clob();
    if (s->CheckForNack(msg))
        return 1;
    g_sink[6] = (int)s;
    return msg->type;
}
// 0xFD612: `mov esi, ebp; call; mov al, [ebp+0x30dd9]`.
extern "C" __declspec(dllexport) bool HarnessReleasePeers(CNetSession *s)
{
    s->FinalisePlayerList();
    return s->m_onlineStage;
}

// ---- p97_cg1 additions ----
// 0x4A1EC0: function pointer called by the outgoing-message dispatcher (0x1B7040).
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_netTypeHook
void *volatile harness_escape_p97[] = { 0  };
// 0xFD562: `push 0; push 0x3e8; push esi; mov eax,ebp; call` with the id in EBX.
extern "C" __declspec(dllexport) void HarnessAddPlayer(CNetSession *s, int a1, int id)
{
    s->RegisterPlayer(id, a1, 0x3e8, 0);
    g_sink[1] = id;
}
// 0x1B7F7E: `mov esi,ebp; push edi; call; test al,al`.
extern "C" __declspec(dllexport) int HarnessAckIn(CNetSession *s, CNetMsgHeader *msg)
{
    g_clob();
    if (s->CheckForAck(msg))
        return 1;
    g_sink[2] = (int)s;
    return msg->type;
}
// 0x1B8051: `mov eax,ebp(msg); mov ebx,esi(player); push size; call`.
extern "C" __declspec(dllexport) void HarnessPlayerMsg(CNetPlayer *p, CNetMsgHeader *msg, int size)
{
    p->ReceiveMessage(msg, size);
    g_sink[3] = size;
}
// 0x14B9C ...: `mov esi, 0x572980; call`.
extern "C" __declspec(dllexport) void HarnessDropPlayers()
{
    g_netSession.ClearAllPlayers();
}
// 0xFE505: `mov eax,edi; call; call 0xfe520`.
extern "C" __declspec(dllexport) void HarnessClearOut(CNetSession *s)
{
    s->ClearSeenMessages();
}
// 0x1B7E29 / 0xFDB05: `mov eax,slot; or ecx,-1; call`.
extern "C" __declspec(dllexport) void HarnessSlotReset(SPeerSlot *s, int id)
{
    s->Reset(id);
    g_sink[4] = id;
}

// ---- p99_cg1 additions ----
void NullFunction() {}
PIN_FUNC(NullFunction);
// 0xFCBDC: `push edi; lea edi,[esi+0x30d10]; call; mov al,1; pop edi`.
extern "C" __declspec(dllexport) int HarnessSyncRestart(CNetSession *s)
{
    CNetClockSync *c = (CNetClockSync *)((char *)s + 0x30d10);
    c->Start();
    return 1;
}

// 0x1B6E97 (CNetPlayer::SendMessages): `mov edx,[esi+8]; push eax; mov eax,[esi+0xc]; push ebp; push edx; call`.
extern "C" __declspec(dllexport) void HarnessQueueMsg(CNetSession *s, int key, const unsigned char *data, int size)
{
    s->AddBufferedReliableMessage(key, data, size);
}

// EA online library (non-LTCG, cdecl): pointers escape, scratch registers clobbered.
extern "C" {
int XlUserGetState(XlUserRefT *r) { ESC(r); g_clob(); return g_sink[3]; }
int XlUserGetError(XlUserRefT *r, int s) { ESC(r); g_clob(); return s + g_sink[4]; }
int XlUserAnswer(XlUserRefT *r, int s, const char *rec) { ESC(r); ESC(rec); g_clob(); return s + g_sink[5]; }
int TagFieldSetNumber(char *buf, int size, const char *tag, int v) { ESC(buf); ESC(tag); g_clob(); buf[0] = (char)v; return size; }
int TagFieldSetString(char *buf, int size, const char *tag, const char *v) { ESC(buf); ESC(tag); ESC(v); g_clob(); buf[1] = *v; return size; }
}
PIN_FUNC(XlUserGetState); PIN_FUNC(XlUserGetError); PIN_FUNC(XlUserAnswer);
PIN_FUNC(TagFieldSetNumber); PIN_FUNC(TagFieldSetString);
// 0xB43D3 (CB3OnlineSignInPage::UpdatePasscode): `lea eax,[edi+0x384]; push eax; push g_xnetLink; call`.
extern "C" __declspec(dllexport) bool HarnessLinkConfig(CXNetLink *link, const char *passcode)
{
    return link->SendPassCode(passcode);
}

// 0xB3744 (0xB36E0): `push esi; push g_xnetLink; call`.
extern "C" __declspec(dllexport) int HarnessLinkSelect(CXNetLink *link, const char *name)
{
    return link->SelectUser(name);
}

// 0x1B79AB (CNetSession::ConstructManager): `lea esi,[edi+0x4e0]; call`.
extern "C" __declspec(dllexport) void HarnessLinkInit(char *obj)
{
    ((CNATDataManager *)(obj + 0x4e0))->Construct();
}
// 0x1B803F: `mov edx,ebp(msg); mov eax,edi(session); call; test al,al`.
extern "C" __declspec(dllexport) int HarnessSeen(CNetSession *s, CNetMsgHeader *msg)
{
    g_clob();
    if (s->MessageIsDuplicate(msg))
        return 1;
    g_sink[6] = (int)s;
    return msg->type;
}

// ---- p166_cg1 additions ----
// 0x1B5D90 CheckPacketParity (src/cg1/online/xnetlink.cpp): packet in ECX, length in ESI (kept).
// esc171: the real body; the g_sink stand-in took pkt=EAX, len=ECX, which moved ReceiveMessages's registers.
bool CheckPacketParity(unsigned char *pkt, int len)
{
    volatile unsigned char *p = pkt;
    unsigned char saved = p[0];
    unsigned char sum = 0;
    unsigned char flag1 = p[0] & 1;
    unsigned char flag2 = p[0] & 2;
    p[0] = 0;
    for (int i = 0; i < len; i++)
        sum ^= p[i];
    sum = (sum & ~1) | flag1;
    sum = (sum & ~2) | flag2;
    p[0] = sum;
    if (sum == saved)
        return true;
    pkt[0] = saved;
    return false;
}
// 0xFC8B1 (CNetSession::Update): `push esi; call` with this on the stack.
extern "C" __declspec(dllexport) void HarnessRecvPump(CNetSession *s)
{
    s->ReceiveMessages();
}

// ---- p208_cg1 additions ----
// 0x6D164 / 0x9D504: `push [value]; mov ecx, 0x572980; call`.
extern "C" __declspec(dllexport) void HarnessSetClockStart(int id)
{
    g_netSession.SetGameID(id);
}

// 0xFC4A4: `push 0x400; push 0x8000; push 0x468928; mov eax,8; lea ecx,[edi+0x307e0]; call` (p351)
extern "C" __declspec(dllexport) void HarnessSessionReset(CNetSession *s)
{
    s->ConstructManager((const int *)((char *)s + 0x307e0), 0x468928, 0x8000, 0x400, 8);
}
