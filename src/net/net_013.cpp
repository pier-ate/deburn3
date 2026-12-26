// Receive handlers of the online session (config/tu_split.csv tu 357, 0xFDB40-0xFE320). Each is
// called with the received message and the session (cdecl: msg, unused, session) and first finds
// the sending player by id.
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

// Message with two 8-word blocks (src/net/net_006.cpp).
struct CNetMsgBlocks : CNetMsgHeader
{
    int a[8];                   // +0x10
    int b[8];                   // +0x30

    bool Receive(int *outA, int *outB);
};

static __forceinline CNetPlayer *FindSender(CNetSession *session, int id)
{
    if (id == session->m_localPlayerId)
        return 0;
    for (int i = 0; i < session->m_numPlayers; i++)
        if (session->m_players[i] && session->m_players[i]->id == id)
            return session->m_players[i];
    return 0;
}

// FUNCTION: 0x000fdb40
void HandleHello(CNetMsgHeader *msg, int unused, CNetSession *session)
{
    CNetPlayer *player = FindSender(session, msg->seq);
    if (!player->m_gotHello) {
        session->m_numHello++;
        player->m_gotHello = true;
    }
}

// FUNCTION: 0x000fe2c0
void HandleBlocks(CNetMsgBlocks *msg, int unused, CNetSession *session)
{
    if (msg->seq != session->m_localPlayerId) {
        for (int i = 0; i < session->m_numPlayers; i++) {
            CNetPlayer *p = session->m_players[i];
            if (p && p->id == msg->seq) {
                if (session->m_players[i] == 0)
                    return;
                msg->Receive(session->m_players[i]->m_blockA, session->m_players[i]->m_blockB);
                return;
            }
        }
    }
}

// FUNCTION: 0x000fe230
// Remembers the newest stamp seen from a player (16-bit clock, 0xFFFF = none yet).
void HandleStamp(int unused, CNetMsgHeader *msg, CNetSession *session)
{
    if (msg->ack != session->m_localPlayerId) {
        int i = 0;
        if (0 < session->m_numPlayers) {
            CNetPlayer **pp = session->m_players;
            while (*pp == 0 || (*pp)->id != msg->ack) {
                i++;
                pp++;
                if (!(i < session->m_numPlayers))
                    return;
            }
            CNetPlayer *player = session->m_players[i];
            if (player) {
                unsigned short last = player->m_4F6;
                if (last == 0xFFFF
                    || (msg->stamp < 0x5555 && last > 0xAAAA)
                    || ((last >= 0x5555 || msg->stamp <= 0xAAAA) && msg->stamp > last))
                    player->m_4F6 = msg->stamp;
            }
        }
    }
}

// Message whose payload sits in a variable-length block (src/net/net_020.cpp).
struct CNetMsgData : CNetMsgHeader
{
    int  size;                  // +0x10
    int  offset;                // +0x14 (pad14 in net_020.cpp): where the payload goes in the snapshot buffer
    char data[1];               // +0x18

    bool Receive(void *out);
};

#include "game/snapshotin.h"        // k2x: g_snapshotIn.data (0x004D5148), the incoming snapshot buffer

// FUNCTION: 0x000fe170
// Copies a snapshot block into the shared buffer, once per newer offset from the sender.
void HandleSnapBlock(CNetMsgData *msg, int unused, CNetSession *session)
{
    CNetPlayer *player = FindSender(session, msg->seq);
    char *buf = g_snapshotIn.data;
    if (buf && player) {
        int off = msg->offset;
        if (off > player->m_4FC) {
            msg->Receive(buf + off);
            player->m_4FC = off;
        }
    }
}

// FUNCTION: 0x000fe1e0
void HandleMark(int unused, CNetMsgHeader *msg, CNetSession *session)
{
    if (msg->ack != session->m_localPlayerId) {
        int i = 0;
        if (0 < session->m_numPlayers) {
            CNetPlayer **pp = session->m_players;
            while (*pp == 0 || (*pp)->id != msg->ack) {
                i++;
                pp++;
                if (!(i < session->m_numPlayers))
                    return;
            }
            CNetPlayer *player = session->m_players[i];
            if (player)
                player->pad4f5 = 1;
        }
    }
}

extern int g_netClock;                  // 0x004A1D84

// --- HandleJoinInfo (0xFDBA0) -------------------------------------------------------------
// A player joined the lobby: add a slot record for it and fold its race result into the local
// score. Views of objects whose real types are not recovered yet.
struct SPeerMsg;
struct SPeerRec;
void PackPeer(SPeerMsg *m, const SPeerRec *r);              // 0x102B80 (m=EAX, r=ECX; src/net/C_vt_003AC6E8.cpp)
void UnpackPeer(const SPeerMsg *m, SPeerRec *r);            // 0x102C00 (r=EAX, m=ECX; src/net/C_vt_003AC6E8.cpp)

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
// w56c: the two ints ApplyPendingProfile gets (a, b) are the session's own +8 / +0xC (the game reads
// `[g_session + 8]`, not the mode object's: the draft read the mode's fields).
struct SSessionView { int pad00[2]; int m_08, m_0c; };
static __forceinline const SSessionView *Sess() { return (const SSessionView *)g_session; }
static __forceinline int ModeKind(CModeObj *m) { return m->Kind(); }
static __forceinline void ModeAddScore(CModeObj *m, int v) { m->AddScore(v); }
// esc399: both values are read before the first AddScore (the game holds g_73B938 in EDI across the
// virtual call): by-value parameters of an inline helper.
static __forceinline void ModeMoveScore(int sub, int add)
{
    const char *session = (const char *)g_session;      // i7s: the session in a local for the first call only (2 -> 0)
    (*(CModeObj **)(session + 0x1b8))->AddScore(-sub);
    ModeAddScore(Mode(), add);
}

#define g_73B934 IN_OBJECT(g_world, 0x12cf34, unsigned char *)  // 0x0073B934 (inside racerPool[0])
#define g_73B924 IN_OBJECT(g_world, 0x12cf24, int *)  // 0x0073B924 / 0x0073B92C / 0x0073B930 (inside racerPool[0])
#define g_73B92C IN_OBJECT(g_world, 0x12cf2c, int *)    // 0x0073B92C
#define g_73B930 IN_OBJECT(g_world, 0x12cf30, int *)    // 0x0073B930
#define RACER() ((CRacer *)p->m_race)

// FUNCTION: 0x000fdba0 HandleJoinInfo
// i7s 37 -> MATCH: ONE ApplyPendingProfile call after an if / else that sets `delta` (VC copies the call into both
// arms, with the pushes behind the value as in the game; two written calls had their pushes hoisted above the
// branch), and ModeMoveScore reads g_session into a local for its first call. The "Left:" text below is history.
// i3n (behaviour fix): UnpackPeer's arguments were crossed. 0xFDC5E passes the racer's record in EAX and the
// slot's message in ECX, and 0x102C00 reads ECX and writes EAX: the join message goes INTO the racer's record.
// w56c 97 -> 37 (behaviour fix included): the two ints ApplyPendingProfile gets are the SESSION's +8 / +0xC
// (`mov esi,[eax+8]` with eax = g_session; the draft read the mode object's m_08/m_0c): SSessionView. The slot
// count `n` is read just before `m_numSlots = n + 1` (not at entry: ESI = n, EDI = msg as the game, the 4-constant
// lands in ESI), the end-block `this` is built in the call (`push 0; lea edi` order), and no `m` local in the
// tail (Mode() re-read for the flag and the Kind==5 test: the game reloads g_session after the first call).
// Left: the game holds b in EBX and pushes a/b inside each ApplyPendingProfile arm after computing the value
// (ours EDI, pushes hoisted above the branch; arm polarity swapped 40, val local 37), and the first
// ModeMoveScore g_session load is in ECX (ours EDX).
// esc399 138 -> 97: stand-in conventions fixed (Func_198250 this=EDI from the real body's shape: `other` in
// ESI across a second call; ApplyPendingProfile's real body with ProfileAdd ESI/EDI, ApplyProfile EAX,
// RefreshMenuLists stack: req=EBX, delta=EDI), 131; the -f98/g_73B938 AddScore pair as an inline helper with
// by-value params (the game reads g_73B938 into EDI before the first virtual call), and one `e` end-block
// pointer for both f98 reads (the first folds to [racer+0x1768]), 97. Left: the slot count is held in ESI
// by the game (EDI + an EDX copy for the first loop test here) and msg in EDI (ours ESI), so the 4-constant
// lands in EDI (game ESI). Tried esc399: `i < n` loop bound (142: the game re-reads m_numSlots per iteration),
// n read before id (neutral, kept). Earlier: for/do-while slot search with a found pointer, n+1 vs m_numSlots-1 slot index, PackPeer/
// UnpackPeer/BreakerKind/BreakerScale stand-in shapes (now the real bodies). Fields by disassembly.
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
            // one call after the if: VC copies it into both arms, as in the game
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
// esc307 MATCH: m_30DE4 read through MATCH_VOLATILE (a volatile load is never folded into comiss, so the game's
// two loads + `comiss xmm1,xmm0` come back without the __m128 frame alignment). Earlier history: (entry compare loads m_30DE4 into XMM0 then m_30D98 into XMM1 (comiss xmm1,xmm0) where mine does comiss xmm0,[mem] (4 bytes short, shifts every jump); the player stores of ids[] are scheduled in a different order (orig: load/store pairs ascending); tried: SPeerList struct local, scalar locals, struct{id,time}+int ids[8], >=/<=/!< orientations, float local for m_30DE4 (scoped too), explicit 8 id stores (93, worse); unsigned short clock compare fixed cmp cx,0xffff and the -1 ECX hoist; suspect: m_30DE4 read through an inline helper/float value kept in XMM0 web; esc116: the ids copy through `int *d = dst->ids` keeps the game's ascending load/store pairs (39 -> 24); entry compare still folds: both-float locals with !(now < last) 41, a forceinline by-value helper 39, !(DE4 > D98) 41; esc224: the esc221 intrinsic `_mm_comige_ss(_mm_set_ss(D98), _mm_set_ss(DE4))` gives the game's two loads and `comiss xmm1,xmm0` but its __m128 temporaries make the frame 16-aligned (push ebp/and esp, 126; in a forceinline helper 144), so it is not the source here)
// A peer list arrived (cdecl: msg, unused, session): remember it for every player that is not in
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
        g_raceMusicId = 0x94414018F8506BD2ui64;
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
