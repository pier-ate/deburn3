// Stand-ins for CNetSession::Func_FC420 (0xFC420) and Func_FC5D0 (0xFC5D0) (round M2).
#include "core/conv.h"
#include "net/netsession_min.h"
#include "cg1/xnetlink.h"
#include "cg1/netconn.h"
#include "net/netmsg.h"
#include "cg1/netclock.h"
#include "common/pin.h"

static void (*volatile s_fp)();
static volatile int s_sink[12];

char g_netBufA468928[0x8000];
char g_netBufB470928[0x8000];
void (*g_netTypeHook)(int);

// Address-taken callbacks keep the standard convention.
bool IsReliableMsgType(int type) { s_fp(); return type != s_sink[0]; }
bool LeaveOnlineSession(int unused, CNetSession *session) { s_fp(); return (int)session != unused; }

// 0x1B5E70: this=ESI, caller-pop.
void CXNetLink::Reset()
{
    s_fp();
    s_sink[1] = (int)this;
    s_fp();
    s_sink[2] = (int)this;
}

// 0x1B5EE0: this=EAX, returns the link state.
int CXNetLink::Connect()
{
    s_sink[3] = (int)this;
    s_fp();
    return s_sink[4];
}

// 0x2159B0 (EA SDK, not LTCG).
void NetConnIdle() { s_fp(); }

// 0xFFF00: this=ECX, owner=EAX, value on the stack (ret 4).
void CNetPlayer::Func_FFF00(int owner, int value)
{
    CONV_STACK(value);
    s_sink[5] = owner << (int)this;
    s_fp();
    s_sink[6] = value;
}

// 0x1B7460: this=EDI, ids=ECX, count=EAX, three stack args (ret 0xC).
void CNetSession::Func_1B7460(const int *ids, int base, int total, int stride, int count)
{
    CONV_STACK(base);
    CONV_STACK(total);
    CONV_STACK(stride);
    s_sink[7] = count << (int)ids;
    s_fp();
    s_sink[8] = (int)this + base;
    for (int *p = (int *)s_sink[2]; p; p = (int *)*p) {
        s_fp();
        *p = 1;
        s_fp();
        p[1] = 2;
    }
    s_fp();
    s_sink[8] = (int)this + total + stride;
}

// 0x1B8AB0: this=ESI, pairs=ECX, session=EDI, count on the stack (ret 4).
void CNetMsgPairTable::Init(SNetMsgPair *pairs, CNetSession *session, int count)
{
    CONV_STACK(count);
    s_sink[9] = s_sink[9] << (int)pairs;
    s_fp();
    s_sink[10] = (int)this + (int)session;
    s_fp();
    s_sink[11] = (int)this;
    s_fp();
    s_sink[3] = (int)this;
    s_fp();
    s_sink[10] = (int)session + count + (int)this;
}

// 0xFE410: this=EAX.
void CNetSession::Func_FE410()
{
    s_sink[11] = (int)this;
    s_fp();
}

// 0xFDAC0: this=EDI (kept), calls out.
void CNetSession::Func_FDAC0()
{
    char *p = (char *)this;
    s_fp();
    for (int i = 0; i < 4; i++) {
        s_fp();
        s_sink[0] += p[i];
    }
    s_sink[1] = p[5];
}
