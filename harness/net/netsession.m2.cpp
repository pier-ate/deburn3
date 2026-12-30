// Stand-ins for CNetSession::Construct (0xFC420) and Prepare (0xFC5D0) (round M2).
#include "core/conv.h"
#include "net/netsession.h"
#include "cg1/xnetlink.h"
#include "cg1/netconn.h"
#include "net/netmsg.h"
#include "cg1/netclock.h"
#include "common/pin.h"

static void (*volatile s_fp)();
static volatile int s_sink[12];

extern char _gacNetReliableMsgBuffer[];
extern char _gacNetAdapterMessageBuffer[];
void (*g_netTypeHook)(int);

// Address-taken callbacks keep the standard convention.
bool IsGameDataMsgType(int type) { s_fp(); return type != s_sink[0]; }
bool ConnectionDropped(int unused, CNetSession *session) { s_fp(); return (int)session != unused; }

// 0x1B5E70: this=ESI, caller-pop.
void CXNetLink::Reset()
{
    s_fp();
    s_sink[1] = (int)this;
    s_fp();
    s_sink[2] = (int)this;
}

// 0x1B5EE0: this=EAX, returns the link state.
int CXNetLink::UpInterface()
{
    s_sink[3] = (int)this;
    s_fp();
    return s_sink[4];
}

// 0x2159B0 (EA SDK, not LTCG).
void NetConnIdle() { s_fp(); }

// 0xFFF00: this=ECX, owner=EAX, value on the stack (ret 4).
void CNetPlayer::Construct(int owner, int value)
{
    CONV_STACK(value);
    s_sink[5] = owner << (int)this;
    s_fp();
    s_sink[6] = value;
}

// 0x1B7460: this=EDI, ids=ECX, count=EAX, three stack args (ret 0xC).
void CNetSession::ConstructManager(const int *ids, int base, int total, int stride, int count)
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
    // The real body (online_002.cpp, MATCH): session arrives in EDI.
    m_pairs = pairs;
    m_session = session;
    for (int i = 0; i < count; i++)
        m_pairs[i].Init(session);
}

// 0xFE410: this=EAX.
void CNetSession::ResetForNewEvent()
{
    s_sink[11] = (int)this;
    s_fp();
}

// (0xFDAC0 is now the real body in src/net/netsession.cpp, p425_net.)
