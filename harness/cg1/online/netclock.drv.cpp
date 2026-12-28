// Harness driver for src/cg1/online/netclock.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "cg1/netclock.h"
#include "common/pin.h"                // ASM_OPAQUE (esc41, R6d)
#include "net/lobby_vstubs.h"

static void (*volatile g_fp)();
int CLobbyClient::GetHostPlayerId() { ASM_OPAQUE(); return m_loginState; }

// online/netpeers 0x1B7160 / 0x1B7240: player=EAX, in=ECX, out=EDX (+5 stack, callee-pop) / id=ECX.
#include "common/conv.h"
int g_slotSink;
void *volatile g_slotA;
void *volatile g_slotB;
void *volatile g_slotC;
void __stdcall RegisterMessageType(CNetPlayer *player, int id, CNetMsgHeader *in, CNetMsgHeader *out,
                                int size, int a, int b, int c)
{
    CONV_STACK(id); CONV_STACK(size); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    g_slotA = player;
    g_slotB = in;
    g_slotC = out;
    g_fp();
    g_slotSink = id + size + a + b + c;
}
void UnRegisterMessageType(CNetPlayer *player, int id)
{
    g_slotA = player;
    g_slotSink = id;
    g_fp();
}
CNetSession g_netSession;
float g_netTime;
SNetMsgPair g_pairs[10];

// 0x2A20D: `push eax; mov edi, 0x5a3718; mov eax, 0x5a3690; call`.
extern "C" __declspec(dllexport) void HarnessClock(CNetClockSync *sync, int clock)
{
    g_fp();
    if ((unsigned short)clock == 0xFFFF)
        clock = 0;
    sync->Update(&g_netTime, (unsigned short)clock);
    g_fp();
}

// 0xFC554 (session in EDI): pairs in ECX, table in ESI; 0xFCBBF: table in EBX; 0xFCBA3.
extern "C" __declspec(dllexport) void HarnessTable(char *session, int count)
{
    CNetMsgPairTable *table = (CNetMsgPairTable *)(session + 0x30d90);
    table->Init((SNetMsgPair *)(session + 0x30a90), (CNetSession *)session, count);
    g_fp();
    table->RegisterAll();
    g_fp();
    table->UnregisterAll();
}
