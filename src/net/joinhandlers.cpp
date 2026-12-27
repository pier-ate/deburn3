// Handlers of messages of an online game: a player's greeting, the results of a player, and the list of the players that
// somebody knows.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/inobject.h"
#include "net/netsession_min.h"
#include "core/conv.h"
#include "core/defs.h"
#include "game/raceobj.h"
#include "app/feloader.h"
#include "cg1/statemachine.h"
#include "app/racetask.h"
#include "frontend/screenmgr.h"
#include "frontend/menuflow.h"
#include "frontend/online/onlinefe.h"
#include "frontend/loadscreen.h"
#include "fx/fxtypes.h"
#include "gamemodes/modec.h"
#include "game/racers.h"
#include "score/scoreprogress.h"
#include "vehicle/netsnapshot.h"
#include <string.h>

static __forceinline CNetPlayer *FindSender(CNetSession *session, int id)
{
    if (id == session->m_localPlayerId)
        return 0;
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i] && session->m_players[i]->id == id)
            return session->m_players[i];
    return 0;
}
#include "game/snapshotin.h"        // g_snapshotIn.data (0x004D5148), the incoming snapshot buffer

// FUNCTION: 0x000fdb40
void HandleHello(CNetMsgHeader *msg, int unused, CNetSession *session)
{
    CNetPlayer *player = FindSender(session, msg->seq);
    if (!player->m_gotHello) {
        session->m_numHello++;
        player->m_gotHello = true;
    }
}

extern int g_netClock;                  // 0x004A1D84

// --- HandleJoinInfo (0xFDBA0) -------------------------------------------------------------
// A player joined the lobby: add a slot record for it and fold its race result into the local
// score. Views of objects whose real types are not recovered yet.
struct SPeerMsg;
struct SPeerRec;
void PackPeer(SPeerMsg *m, const SPeerRec *r);              // 0x102B80 (m=EAX, r=ECX; src/net/networkplayer.cpp)
void UnpackPeer(const SPeerMsg *m, SPeerRec *r);            // 0x102C00 (r=EAX, m=ECX; src/net/networkplayer.cpp)

struct SJoinData { int d[14]; };                            // 0x38 bytes copied into the slot at +0x14
struct CNetMsgJoin : CNetMsgHeader
{
    SJoinData data;             // +0x10
};

// The player's vtable slot 2: its display name.
struct CNetPlayerNameView
{
    virtual void V0();
    virtual void V1();
    virtual const char *GetName();
};

// The game-mode object behind g_session+0x1B8 (vtable slot 37: kind, slot 59: score delta).
class CModeObj
{
public:
    virtual void V00(); virtual void V01(); virtual void V02(); virtual void V03(); virtual void V04();
    virtual void V05(); virtual void V06(); virtual void V07(); virtual void V08(); virtual void V09();
    virtual void V10(); virtual void V11(); virtual void V12(); virtual void V13(); virtual void V14();
    virtual void V15(); virtual void V16(); virtual void V17(); virtual void V18(); virtual void V19();
    virtual void V20(); virtual void V21(); virtual void V22(); virtual void V23(); virtual void V24();
    virtual void V25(); virtual void V26(); virtual void V27(); virtual void V28(); virtual void V29();
    virtual void V30(); virtual void V31(); virtual void V32(); virtual void V33(); virtual void V34();
    virtual void V35(); virtual void V36();
    virtual int  Kind();                                    // slot 37 (+0x94)
    virtual void V38(); virtual void V39();
    virtual void V40(); virtual void V41(); virtual void V42(); virtual void V43(); virtual void V44();
    virtual void V45(); virtual void V46(); virtual void V47(); virtual void V48(); virtual void V49();
    virtual void V50(); virtual void V51(); virtual void V52(); virtual void V53(); virtual void V54();
    virtual void V55(); virtual void V56(); virtual void V57(); virtual void V58();
    virtual void AddScore(int v);                           // slot 59 (+0xEC)

    char   pad04[4];
    int    m_08, m_0c;
    char   pad10[0x72 - 0x10];
    bool   m_72, m_73;
};
static __forceinline CModeObj *Mode() { return *(CModeObj **)((char *)g_session + 0x1b8); }
// The two ints ApplyPendingProfile gets (a, b) are the session's own +8 / +0xC, not the mode object's.
struct SSessionView { int pad00[2]; int m_08, m_0c; };
static __forceinline const SSessionView *Sess() { return (const SSessionView *)g_session; }
static __forceinline int ModeKind(CModeObj *m) { return m->Kind(); }
static __forceinline void ModeAddScore(CModeObj *m, int v) { m->AddScore(v); }
// Takes `sub` off the mode's score and adds `add`. Both values must be read before the first AddScore, so they must be
// parameters by value.
static __forceinline void ModeMoveScore(int sub, int add)
{
    const char *session = (const char *)g_session;      // must be a local for the first call only
    (*(CModeObj **)(session + 0x1b8))->AddScore(-sub);
    ModeAddScore(Mode(), add);
}

#define g_73B934 IN_OBJECT(g_world, 0x12cf34, unsigned char *)  // 0x0073B934 (inside racerPool[0])
#define g_73B924 IN_OBJECT(g_world, 0x12cf24, int *)  // 0x0073B924 / 0x0073B92C / 0x0073B930 (inside racerPool[0])
#define g_73B92C IN_OBJECT(g_world, 0x12cf2c, int *)    // 0x0073B92C
#define g_73B930 IN_OBJECT(g_world, 0x12cf30, int *)    // 0x0073B930
#define RACER() ((CRacer *)p->m_race)

// FUNCTION: 0x000fdba0 HandleJoinInfo
// The results of a player arrive (probably of one who has finished a crash event): gives the player a slot, copies the message into the
// record of the player's racer, adds up the score with its multiplier and, in the online crash modes, tells the profile.
// Mode() must be read anew at each use, and `n` just before m_numSlots is counted up.
void HandleJoinInfo(CNetMsgJoin *msg, int unused, CNetSession *session)
{
    if (!g_fe_5A3759)
        return;
    int id = msg->seq;
    SNetSlot *known = 0;
    for (int i = 0; i < session->m_numSlots; i++) {
        if (id == session->m_slots[i].id) {
            known = &session->m_slots[i];
            break;
        }
    }
    if (known)
        return;
    int n = session->m_numSlots;
    session->m_numSlots = n + 1;
    SNetSlot *ns = &session->m_slots[session->m_numSlots - 1];
    if (msg->flags & NETMSG_PENDING) {
        *(SJoinData *)&ns->m_14 = msg->data;
        msg->flags &= ~NETMSG_PENDING;
    }
    CNetPlayer *p = session->FindPlayer(id);
    strncpy((char *)&ns->m_04, ((CNetPlayerNameView *)p)->GetName(), 0x10);
    ns->id = id;
    ns->m_4C = 1;
    if (RACER()) {
        UnpackPeer((const SPeerMsg *)&ns->m_14, (SPeerRec *)((char *)RACER() + 0x10d0));
        RACER()->Retire(ns->m_18);
        if (((CRacerEndBlock *)((char *)RACER() + 0x16d0))->Func_198250(false, RACER())) {
            CRacerEndBlock *e = (CRacerEndBlock *)((char *)RACER() + 0x16d0);
            ns->m_44 += e->f98 - g_73B938;
            ModeMoveScore(e->f98, g_73B938);
        }
        PackPeer((SPeerMsg *)&ns->m_14, (const SPeerRec *)((char *)RACER() + 0x16d0));
    }
    if (ModeKind(Mode()) == 5 && Mode()->m_72) {
        if (g_73B8A8) {
            int v;
            switch (BreakerKind(&g_breakerState, g_73B934, ns->m_3C)) {
            case 4:
                v = -2;
                break;
            case 5:
                v = 2;
                break;
            case 6:
                g_73B92C = 4;
                ns->m_34 = 4;
                goto scaled;
            default:
                v = 1;
                break;
            }
            g_73B92C = v;
            ns->m_34 = v;
        scaled:
            g_73B938 = BreakerScale(g_73B924, g_73B930, g_73B92C);
            ns->m_40 = BreakerScale(ns->m_2C, ns->m_38, ns->m_34);
        }
        ModeAddScore(Mode(), ns->m_40);
        ModeAddScore(Mode(), g_73B938);
    }
    if (ModeKind(Mode()) == 4 || ModeKind(Mode()) == 5) {
        bool flag = ModeKind(Mode()) == 4 ? Mode()->m_73 : Mode()->m_72;
        if (flag) {
            int a = Sess()->m_08, b = Sess()->m_0c;
            int delta;
            if (ModeKind(Mode()) == 5)
                delta = ns->m_40 + g_73B938;
            else
                delta = g_73B938;
            // must be one call after the if
            ApplyPendingProfile(&g_frontEndRequest, delta, a, b);
        }
    }
}

// Message carrying a peer list (payload at +0x10).
struct CNetMsgPeers : CNetMsgHeader
{
    SPeerList list;             // +0x10
};

// FUNCTION: 0x000fde90
// A peer list arrived: remember it for every player that is not in
// it, and if it is newer than the session's own clock drop back to the lobby menu.
void HandlePeerList(CNetMsgPeers *msg, int unused, CNetSession *session)
{
    // MATCH_VOLATILE: only form found for the unfolded compare (forms tried listed above the function).
    if (session->m_30DEC && session->m_30D98 >= *(const MATCH_VOLATILE float *)&session->m_30DE4)
        return;
    int from = msg->seq;
    struct { int id; float time; } list;
    int ids[8];
    if (msg->flags & NETMSG_PENDING) {
        list.id = msg->list.id;
        list.time = msg->list.time;
        for (int i = 0; i < 8; i++)
            ids[i] = msg->list.ids[i];
        msg->flags &= ~NETMSG_PENDING;
    }
    if (session->m_30DEC) {
        for (int i = 0; i < 8; i++) {
            if (session->m_rankOrder[i] == list.id)
                return;
            if (session->m_rankOrder[i] == session->m_30DE8)
                break;
        }
    }
    if (list.time < session->m_30D98) {
        if (g_feFade.m_screen)
            g_feFade.Reset();
        *((char *)&g_menuFlow + 0x6B1) = 0;
        g_menuFlow.m_state630.m_82 = false;
        g_initialMenuState = 0x94414018F8506BD2ui64;
        g_menuFlow.SetState(0x94413FA737AAA797ui64, 0);
        if (g_game.mode == 5) {
            g_game.thing = &g_frontEnd;
            g_game.state = 6;
        }
        g_menuFlow.m_state630.m_82 = false;
    }
    int n = 0;
    do {
        if (ids[n] == -1) {
            ids[n] = from;
            break;
        }
        n++;
    } while (n < 8);
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (!p)
            continue;
        int j = 0;
        do {
            if (ids[j] == p->id)
                goto next;
            j++;
        } while (j < 8);
        if (!(p->m_bd0 & 1)) {
            SPeerList *dst = &p->m_peers;
            dst->id = list.id;
            dst->time = list.time;
            int *d = dst->ids;
            for (int k = 0; k < 8; k++)
                d[k] = ids[k];
            int clock = g_netClock;
            if ((unsigned short)clock == 0xFFFF)
                clock = 0;
            if (p->m_bd0 & 2)
                p->m_bd0 &= ~2;
            p->m_bdc = (unsigned short)clock;
            p->m_bd3 = 0xB;
            p->m_bd2 = 1;
            p->m_bd0 |= 1;
        }
    next:;
    }
    session->m_30DE8 = list.id;
    session->m_30DE4 = list.time;
    session->m_30DEC = true;
}
