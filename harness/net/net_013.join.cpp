// Stand-ins for HandleJoinInfo (0xFDBA0): the session's player lookup, the racer/score callees, the
// mode object behind g_session+0x1B8 and the globals the handler reads.
#include "common/pin.h"
#include "common/conv.h"
#include "net/netsession_min.h"
#include "frontend/loadscreen.h"
#include "fx/fxtypes.h"
#include "gamemodes/modec.h"
#include "game/racers.h"
#include "score/scoreprogress.h"
#include "vehicle/netsnapshot.h"

static void (*volatile g_joinFp)();
volatile int g_joinSink, g_joinSink2;

bool g_fe_5A3759;
int g_73B8A8, g_73B938;
unsigned char g_73B934;
int g_73B924, g_73B92C, g_73B930;
CBreakerState g_breakerState;
CFrontEndRequest g_frontEndRequest;
static char g_joinSessionStorage[0x1C8];
CSnapSession *g_session = (CSnapSession *)g_joinSessionStorage;
// esc329: re-escaped g_73B92C (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// esc312: re-escaped g_73B938 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_joinEscape[] = { &g_session, &g_73B8A8, &g_73B934, &g_73B924, &g_73B930,
                                  &g_breakerState, &g_frontEndRequest, &g_fe_5A3759, &g_73B938, &g_73B92C };

// 0x1B7E70 CNetSession::FindPlayer: this=EDI, id=EBX (the real body).
CNetPlayer *CNetSession::FindPlayer(int id)
{
    if (id == m_localPlayerId)
        return 0;
    for (int i = 0; i < m_numPlayers; i++)
        if (m_players[i] && m_players[i]->id == id)
            return m_players[i];
    return 0;
}

// 0x18E050 CRacer::Retire: this=EAX, reason on the stack (ret 4).
void CRacer::Retire(int reason) { CONV_STACK(reason); g_joinSink = (int)this; g_joinFp(); g_joinSink = reason; }
// 0x198250: this=EDI, force/racer on the stack (ret 8).
bool CRacerEndBlock::Func_198250(bool force, CRacer *racer)
{
    CONV_STACK(force);
    CONV_STACK(racer);
    g_joinFp();
    g_joinSink = (int)racer + force;
    g_joinSink += f98;
    g_joinSink += f94;
    return g_joinSink != 0;
}

// 0x102B80 / 0x102C00: (EAX, ECX) caller-pop.
void PackPeer(struct SPeerMsg *m, const struct SPeerRec *r) { g_joinSink = *(const int *)m << (int)r; g_joinFp(); }
void UnpackPeer(const struct SPeerMsg *m, struct SPeerRec *r) { g_joinSink2 = *(const int *)m << (int)r; g_joinFp(); }

// 0x17DC40 (a=AL, b=CL, state=EDX) and 0x17DCA0 (a=EAX, mode=ECX, b=EDX).
// The real bodies (src/fx/C_vt_003B122C.cpp).
int BreakerKind(const CBreakerState *state, unsigned char a, unsigned char b)
{
    if (a & 1)
        return 4;
    if (state->m_4fa) {
        if (b & 1)
            return 4;
        if ((a & 4) && (b & 4))
            return 6;
        if ((a & 2) && (b & 2))
            return 5;
        return 9;
    }
    if (a & 4)
        return 6;
    return (a & 2) == 2 ? 5 : 9;
}
int BreakerScale(int b, int a, int mode)
{
    int r = a + b;
    switch (mode) {
    case 4:
        r = (int)((float)r * 4.0f);
        break;
    case 2:
        r = (int)((float)r * 2.0f);
        break;
    case -2:
        r = (int)((float)r * 0.5f);
        break;
    }
    if (g_breakerState.m_override != -1)
        r = g_breakerState.m_override;
    return r;
}

// 0x61E00: req=EBX, delta=EDI, a/b on the stack (ret 8).
void __stdcall ApplyPendingProfile(CFrontEndRequest *req, int delta, int a, int b)
{
    CONV_STACK(a);
    CONV_STACK(b);
    g_joinSink = (int)req;
    g_joinSink += delta;
    g_joinFp();
    g_joinSink += a + b;
}
