// Handlers of three reliable messages of an online game: a player's greeting before the event, the start of the event, and the
// results of a player after it (nothing about joining a game, in spite of the file's name).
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
#include "net/netsession.h"
#include "core/conv.h"
#include "core/defs.h"
#include "game/b3game.h"
#include "app/feloader.h"
#include "cg1/statemachine.h"
#include "app/racetask.h"
#include "frontend/screenmgr.h"
#include "frontend/menuflow.h"
#include "frontend/online/onlinefe.h"
#include "frontend/loadscreen.h"
#include "fx/fxtypes.h"
#include "world/eventmarkers.h"         // PICKUP_
#include "game/gamemodes.h"             // ONLINETYPE_
#include "gamemodes/onlinemodeglobals.h"
#include "game/racers.h"
#include "score/scoreprogress.h"
#include "vehicle/snapshotbuffer.h"
#include "gamemodes/gamemode.h"         // COnlineJointCrashMode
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
// A player is ready for the event (the host gets this): counted once a player. When all have said it the host names the time of
// the start (UpdateWaitInitCountdownHost, gamemodes/onlinemode.cpp).
void HandleHello(CNetMsgHeader *msg, int unused, CNetSession *session)
{
    CNetPlayer *player = FindSender(session, msg->senderId);
    if (!player->m_gotHello) {
        session->m_numHello++;
        player->m_gotHello = true;
    }
}

extern int g_netClock;                  // 0x004A1D84

// --- HandlePlayerResult (0xFDBA0) -------------------------------------------------------------
// Views of objects whose real types are not recovered yet.
struct SResultMsg;
struct SResultRec;
void PackResult(SResultMsg *m, const SResultRec *r);              // 0x102B80 (m=EAX, r=ECX; src/net/networkplayer.cpp)
void UnpackResult(const SResultMsg *m, SResultRec *r);            // 0x102C00 (r=EAX, m=ECX; src/net/networkplayer.cpp)

struct SPlayerResultData { int d[14]; };                            // 0x38 bytes copied into the slot at +0x14
// The message itself (type 0xC): the results of the player who sent it (SResultMsg).
struct CNetMsgPlayerResult : CNetMsgHeader
{
    SPlayerResultData data;             // +0x10
};

#include "net/networkplayer.h"          // CB3NetworkPlayer: CNetPlayer with its virtual functions

// The rules of the game mode that runs. The members of COnlineJointCrashMode are read only where the kind of the mode was tested.
static __forceinline COnlineJointCrashMode *Mode() { return (COnlineJointCrashMode *)g_session->mode; }
// The stage's track, as the two halves ApplyPendingProfile gets.
static __forceinline const int *StageTrack() { return (const int *)&g_session->setup.track; }
static __forceinline int ModeKind(CB3StageLogic *m) { return m->GetOnlineGameModeType(); }
static __forceinline void ModeAddScore(CB3StageLogic *m, int v) { m->IncrementTotalScore(v); }
// Takes `sub` off the mode's score and adds `add`. Both values must be read before the first AddScore, so they must be
// parameters by value.
static __forceinline void ModeMoveScore(int sub, int add)
{
    const CStageBase *session = g_session;      // must be a local for the first call only
    session->mode->IncrementTotalScore(-sub);
    ModeAddScore(Mode(), add);
}

#define g_localCrashPickups IN_OBJECT(g_world, 0x12cf34, unsigned char *)  // 0x0073B934 (inside racerPool[0])
#define g_localCrashDamage IN_OBJECT(g_world, 0x12cf24, int *)  // 0x0073B924 / 0x0073B92C / 0x0073B930 (inside racerPool[0])
#define g_localCrashMultiplier IN_OBJECT(g_world, 0x12cf2c, int *)    // 0x0073B92C
#define g_localCashBonus IN_OBJECT(g_world, 0x12cf30, int *)    // 0x0073B930
#define RACER() ((CRacer *)p->m_race)

// FUNCTION: 0x000fdba0 HandlePlayerResult
// The results of a player arrive, which every console sends to every other at the end of an event (UpdateSendResults 0x2A720):
// takes a record in the table of results, copies the message into the player's racer, adds up the score with its multiplier
// and, in the online crash modes, tells the profile.
// Mode() must be read anew at each use, and `n` just before m_numResults is counted up.
void HandlePlayerResult(CNetMsgPlayerResult *msg, int unused, CNetSession *session)
{
    if (!g_onlineStage)
        return;
    int id = msg->senderId;
    SNetPlayerResult *known = 0;
    for (int i = 0; i < session->m_numResults; i++) {
        if (id == session->m_results[i].id) {
            known = &session->m_results[i];
            break;
        }
    }
    if (known)
        return;
    int n = session->m_numResults;
    session->m_numResults = n + 1;
    SNetPlayerResult *ns = &session->m_results[session->m_numResults - 1];
    if (msg->flags & NETMSG_PENDING) {
        *(SPlayerResultData *)&ns->m_tag = msg->data;
        msg->flags &= ~NETMSG_PENDING;
    }
    CNetPlayer *p = session->FindPlayer(id);
    strncpy(ns->name, ((CB3NetworkPlayer *)p)->GetName(), 0x10);
    ns->id = id;
    ns->hasResult = 1;
    if (RACER()) {
        UnpackResult((const SResultMsg *)&ns->m_tag, (SResultRec *)&RACER()->progress);
        RACER()->Retire(ns->finishReason);
        if (RACER()->progress.finalScore.SwapStolenScores(false, RACER())) {
            CRacerEndBlock *e = &RACER()->progress.finalScore;
            ns->totalScore += e->crashTotal - g_localCrashScore;
            ModeMoveScore(e->crashTotal, g_localCrashScore);
        }
        PackResult((SResultMsg *)&ns->m_tag, (const SResultRec *)&RACER()->progress.finalScore);
    }
    if (ModeKind(Mode()) == ONLINETYPE_CRASH_COOPERATIVE && Mode()->m_crashResultsSent) {
        if (g_localFinishState) {
            int v;
            switch (MultiplierKind(&g_crashScore, g_localCrashPickups, ns->crashPickups)) {
            case PICKUP_HEARTBREAKER:
                v = -2;                 // half
                break;
            case PICKUP_MULTIPLIER_1:
                v = 2;
                break;
            case PICKUP_MULTIPLIER_2:
                g_localCrashMultiplier = 4;
                ns->crashMultiplier = 4;
                goto scaled;
            default:
                v = 1;
                break;
            }
            g_localCrashMultiplier = v;
            ns->crashMultiplier = v;
        scaled:
            g_localCrashScore = CrashScoreScale(g_localCrashDamage, g_localCashBonus, g_localCrashMultiplier);
            ns->crashTotal = CrashScoreScale(ns->crashDamage, ns->cashBonus, ns->crashMultiplier);
        }
        ModeAddScore(Mode(), ns->crashTotal);
        ModeAddScore(Mode(), g_localCrashScore);
    }
    if (ModeKind(Mode()) == ONLINETYPE_CRASH_COMPETITIVE || ModeKind(Mode()) == ONLINETYPE_CRASH_COOPERATIVE) {
        bool flag = ModeKind(Mode()) == ONLINETYPE_CRASH_COMPETITIVE ? Mode()->m_resultsSent : Mode()->m_crashResultsSent;
        if (flag) {
            int trackLo = StageTrack()[0], trackHi = StageTrack()[1];
            int delta;
            if (ModeKind(Mode()) == ONLINETYPE_CRASH_COOPERATIVE)
                delta = ns->crashTotal + g_localCrashScore;
            else
                delta = g_localCrashScore;
            // must be one call after the if
            ApplyPendingProfile(&g_frontEndRequest, delta, trackLo, trackHi);
        }
    }
}

// The message that starts an event (type 0xB): who started it, when it begins, and who has been told (payload at +0x10).
struct CNetMsgStartCountdown : CNetMsgHeader
{
    SStartCountdown list;             // +0x10
};

// FUNCTION: 0x000fde90
// The start of an event is announced: remembers who started it and the time at which it begins, and passes the message on to
// every player who is not in its list yet. When that time is already past, the menus go to the loading screen at once, out of a
// race too. Ignored when an accepted start has begun, or when its starter stands in the rank order before the accepted one's
// starter, or is the same.
void HandleStartCountdown(CNetMsgStartCountdown *msg, int unused, CNetSession *session)
{
    // MATCH_VOLATILE: needed for the unfolded compare.
    if (session->m_startReceived && session->m_sessionClock >= *(const MATCH_VOLATILE float *)&session->m_startTime)
        return;
    int from = msg->senderId;
    struct { int id; float time; } list;        // who started the event, and when it begins
    int ids[8];                                 // the players who have been told
    if (msg->flags & NETMSG_PENDING) {
        list.id = msg->list.id;
        list.time = msg->list.time;
        for (int i = 0; i < 8; i++)
            ids[i] = msg->list.ids[i];
        msg->flags &= ~NETMSG_PENDING;
    }
    if (session->m_startReceived) {
        for (int i = 0; i < 8; i++) {
            if (session->m_rankOrder[i] == list.id)
                return;
            if (session->m_rankOrder[i] == session->m_startOwner)
                break;
        }
    }
    if (list.time < session->m_sessionClock) {
        if (g_frontEndShared.m_screen)
            g_frontEndShared.Reset();
        g_menuFlow.m_onlineLoginToLobby.m_uploadResults = false;
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = false;
        g_initialMenuState = kMenuStateOnlineLoginToLobby;
        g_menuFlow.SetState(kMenuStateLoading, 0);
        if (g_game.mode == GAMESTATE_RUN) {
            g_game.nextTask = &g_frontEnd;
            g_game.state = GAMESTATE_LEAVE_STAGE;
        }
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = false;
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
        if (!(p->m_startMsg.flags & NETMSG_PENDING)) {
            SStartCountdown *dst = &p->m_startData;
            dst->id = list.id;
            dst->time = list.time;
            int *d = dst->ids;
            for (int k = 0; k < 8; k++)
                d[k] = ids[k];
            int clock = g_netClock;
            if ((unsigned short)clock == 0xFFFF)
                clock = 0;
            if (p->m_startMsg.flags & NETMSG_STALE)
                p->m_startMsg.flags &= ~NETMSG_STALE;
            p->m_startMsg.stamp = (unsigned short)clock;
            p->m_startMsg.type = NETMSGTYPE_START;
            p->m_startMsg.reliable = NETMSGREL_RELIABLE;
            p->m_startMsg.flags |= NETMSG_PENDING;
        }
    next:;
    }
    session->m_startOwner = list.id;
    session->m_startTime = list.time;
    session->m_startReceived = true;
}
