// Stand-ins for HandlePlayerResult (0xFDBA0): the session's player lookup, the racer/score callees, the
// mode object behind g_session+0x1B8 and the globals the handler reads.
#include "core/inobject.h"
#include "common/pin.h"
#include "common/conv.h"
#include "net/netsession.h"
#include "frontend/raceresults.h"
#include "fx/fxtypes.h"
#include "gamemodes/onlinemodeglobals.h"
#include "game/racers.h"
#include "score/scoreprogress.h"
#include "vehicle/snapshotbuffer.h"

static void (*volatile g_joinFp)();
volatile int g_joinSink, g_joinSink2;

#define g_onlineStage IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759
#define g_localCrashPickups IN_OBJECT(g_world, 0x12cf34, unsigned char *)  // 0x0073B934
#define g_localCrashDamage IN_OBJECT(g_world, 0x12cf24, int *)  // 0x0073B924
#define g_localCrashMultiplier IN_OBJECT(g_world, 0x12cf2c, int *)  // 0x0073B92C
#define g_localCashBonus IN_OBJECT(g_world, 0x12cf30, int *)  // 0x0073B930
CFrontEndRequest g_frontEndRequest;
static char g_joinSessionStorage[0x1C8];
// esc329: re-escaped g_localCrashMultiplier (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// esc312: re-escaped g_localCrashScore (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_joinEscape[] = { &g_session, &g_localFinishState, &g_localCrashPickups, &g_localCrashDamage, &g_localCashBonus,
                                  &g_crashScore, &g_frontEndRequest, &g_onlineStage, &g_localCrashScore, &g_localCrashMultiplier };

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
bool CRacerEndBlock::SwapStolenScores(bool force, CRacer *racer)
{
    CONV_STACK(force);
    CONV_STACK(racer);
    // esc399: the real body's shape (0x198250): an opaque test, `other` (ESI) computed from racer and
    // kept across a second call, then the swap; LTCG leaves `this` in the callers' EDI.
    g_joinFp();
    if (!g_joinSink)
        return false;
    CRacerEndBlock *other = (CRacerEndBlock *)(g_joinSink2 + *(char *)((char *)racer + 0x19bc));
    g_joinFp();
    if (g_joinSink != 4 || force) {
        if (other->finishReason && (scoreStolen || other->scoreStolen)) {
            int t = crashDamage;
            crashDamage = other->crashDamage;
            other->crashDamage = t;
            t = crashTotal;
            crashTotal = other->crashTotal;
            other->crashTotal = t;
            return true;
        }
    }
    return false;
}

// 0x102B80 (message EAX, record ECX) / 0x102C00 (record EAX, message ECX): caller-pop.
void PackResult(struct SResultMsg *m, const struct SResultRec *r) { g_joinSink = *(const int *)m << (int)r; g_joinFp(); }
void UnpackResult(const struct SResultMsg *m, struct SResultRec *r) { g_joinSink2 = *(const int *)r << (int)m; g_joinFp(); }

// 0x17DC40 (a=AL, b=CL, state=EDX) and 0x17DCA0 (a=EAX, mode=ECX, b=EDX).
// The real bodies (src/fx/crashcount.cpp).
int MultiplierKind(const CB3CrashScore *state, unsigned char a, unsigned char b)
{
    if (a & 1)
        return 4;
    if (state->m_cooperative) {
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
int CrashScoreScale(int b, int a, int mode)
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
    if (g_crashScore.m_override != -1)
        r = g_crashScore.m_override;
    return r;
}

// 0x61E00: req=EBX, delta=EDI, a/b on the stack (ret 8).
// esc399: the real body (src/frontend/raceresults.cpp) with its callees' conventions (esc382).
SProfileRecord *g_profile;
// 0x1B760 (profile=ESI, delta=EDI, two stack args, ret 8).
void __stdcall AddCrashDamage(int delta, SProfileRecord *profile, int a, int b)
{
    CONV_STACK(a); CONV_STACK(b);
    g_joinFp();
    ((int *)profile)[0x44 / 4] += delta;
    ((int *)profile)[0x48 / 4] += delta;
}
// 0x1BE60 ApplyProfile (record=EAX).
void ApplyProfile(SProfileRecord *record)
{
    g_joinSink = (int)record;
    g_joinFp();
}
// 0x62470 (req on the stack, ret 4).
void __stdcall FindNewAwards(CFrontEndRequest *req)
{
    CONV_STACK(req);
    g_joinSink = (int)req;
    g_joinFp();
}
void __stdcall ApplyPendingProfile(CFrontEndRequest *req, int delta, int a, int b)
{
    CONV_STACK(a);
    if (req->m_creditPending) {
        req->m_creditPending = false;
        SProfileRecord *profile = g_profile;
        AddCrashDamage(delta, profile, a, b);
        ApplyProfile(profile);
        FindNewAwards(req);
    }
}
