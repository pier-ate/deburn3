// Stand-ins for the callees of COnlineScreen3ABF9C::Func_B0E50 (0xB0E50), p355_fron.
#include "frontend/online/screens_C_vt_003ABF9C.h"
#include "net/netsession_min.h"
#include "cg1/lobbyclient.h"
#include "common/conv.h"
#include "common/align.h"
#include "common/pin.h"

static void (*volatile g_beClob)();
static volatile int g_beSink[8];

// 0x1BD3C0 CLobbyClient::FindOwnRankEntry: this=EDI; the real body (matches in online_005).
int CLobbyClient::FindOwnRankEntry()
{
    for (int i = 0; i < RankQueryCount(m_rankQuery); i++) {
        unsigned flags;
        if (RankQueryGetFlags(m_rankQuery, i, &flags) != 0)
            return -1;
        if (flags & 1)
            return i;
    }
    return -1;
}
// 0x21ABF0 non-LTCG rank library.
int RankQueryGetFlags(RankQueryT *q, int entry, unsigned *flags)
{
    g_beSink[0] = (int)q + entry;
    g_beClob();
    *flags = g_beSink[1];
    return g_beSink[2];
}
PIN_FUNC(RankQueryGetFlags);
// 0x21AD80: cdecl (q, a, b).
int RankQueryFunc_21AD80(RankQueryT *q, int a, int b)
{
    g_beSink[3] = (int)q + a + b;
    g_beClob();
    return g_beSink[4];
}
PIN_FUNC(RankQueryFunc_21AD80);
// 0xB1EA0: stdcall (screen, first), an `and esp,-16` frame; returns bool.
bool __stdcall Func_B1EA0(COnlineScreen3ABF9C *screen, int first)
{
    CONV_STACK(screen); CONV_STACK(first);
    ALIGN_NEED();
    g_beSink[5] = (int)screen + first;
    g_beClob();
    return g_beSink[6] != 0;
}
