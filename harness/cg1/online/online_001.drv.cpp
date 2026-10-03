// Harness driver for src/cg1/online/online_001.cpp.
#include <string.h>
#include "net/netsession_min.h"
#include "cg1/netpeers.h"
#include "common/pin.h"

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
void DispatchMsgSlot(CNetMsgHeader *msg, CNetPlayer *player);

// 0x1B6840 SPeerSlot::Reset: this=EAX (kept), id=ECX; clobbers ECX, EDX and XMM0.
static float g_resetConst;
void SPeerSlot::Reset(int newId)
{
    float c = g_resetConst;
    unsigned char *p = (unsigned char *)this;
    *(int *)(p + 0x14) = newId;
    *(int *)p = 4;
    *(float *)(p + 0x2c) = c;
    *(float *)(p + 0x54) = c;
    int zero = 0;
    *(int *)(p + 0x1c) = zero;
    *(int *)(p + 0x20) = zero;
    *(int *)(p + 0x30) = zero;
    p[0x34] = 0;
    for (int i = 0x58; i <= 0x5e; i++)
        p[i] = 0;
    int neg = -1;
    *(int *)(p + 4) = neg;
    *(int *)(p + 8) = neg;
    *(int *)(p + 0xc) = neg;
    *(int *)(p + 0x10) = neg;
    *(int *)(p + 0x18) = neg;
    *(int *)(p + 0x24) = neg;
    *(int *)(p + 0x28) = neg;
    for (int k = 0x60; k <= 0x80; k += 0x10) {
        p[k] = 0;
        p[k + 1] = 0xff;
        p[k + 2] = 0;
        p[k + 3] = (unsigned char)neg;
        *(int *)(p + k + 4) = neg;
        *(int *)(p + k + 8) = neg;
        *(unsigned short *)(p + k + 0xc) = 0xffff;
    }
}
// 0x1B6E10 CNetPlayer::Func_1B6E10: this=ESI (kept).
void CNetPlayer::Func_1B6E10()
{
    g_clob();
    g_sink[1] = m_numMsgSlots;
    g_sink[2] = id;
}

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
    t->ResetAll();
    g_sink[4] = v;
    return ((int *)t)[0x524 / 4];
}
// 0x1B8064: `lea edx,[edi+0x4e0]` (table), value in ESI, id in EDI.
extern "C" __declspec(dllexport) void HarnessSetValue(char *obj, int id, int value)
{
    g_clob();
    SetPeerValue((SPeerTable *)(obj + 0x4e0), id, value);
    g_sink[5] = id + value;
}
PIN_FUNC(OnPeerMsg);
// 0x102447: `mov esi,[ebp+8]; mov edi,8; call`.
extern "C" __declspec(dllexport) void HarnessMsgSlot(CNetPlayer *p, int value)
{
    g_clob();
    p->Func_1B73F0(8, value);
}
// 0xFC9DC: `push esi; call` (this on the stack).
extern "C" __declspec(dllexport) void HarnessPumpPlayers()
{
    g_netSession.Func_1B7EB0();
}
// 0xFFF0C: this=ESI, owner=EAX, the stack argument stored afterwards.
extern "C" __declspec(dllexport) void HarnessPlayerReset(CNetPlayer *p, int owner, int arg)
{
    p->Reset(owner);
    ((int *)p)[0x1654 / 4] = arg;
}

// 0x1B7A8D: `lea ecx,[esi+0x4e0]; mov eax,edi; push [esp+0xc]; push esi; call`.
extern "C" __declspec(dllexport) int HarnessAttach(char *obj, SPeerOwner *owner, int b)
{
    SPeerLink *l = (SPeerLink *)(obj + 0x4e0);
    l->Attach(owner, (int)obj, b);
    g_clob();
    return g_sink[6];
}
// 0xFCA59: `lea esi,[edi+0x4e0]; call; test al,al`.
extern "C" __declspec(dllexport) int HarnessClose(char *obj)
{
    SPeerLink *l = (SPeerLink *)(obj + 0x4e0);
    return l->Close() ? 1 : 0;
}
// 0x1B80AA: `mov ebx,ebp; mov esi,eax; call`.
extern "C" __declspec(dllexport) void HarnessDispatch(CNetMsgHeader *msg, CNetPlayer *p)
{
    DispatchMsgSlot(msg, p);
}
// 0x1024AF: `mov edi,this; call`.
extern "C" __declspec(dllexport) void HarnessPlayerClear(CNetPlayer *p)
{
    p->Func_1B7380();
}
