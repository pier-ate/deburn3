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

// --- HandlePlayerResult (0xFDBA0) -------------------------------------------------------------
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
    virtual void Prepare();
    virtual void Release();
    virtual const char *GetName();
};

// The game-mode object behind g_session+0x1B8 (vtable slot 37: kind, slot 59: score delta).
class CModeObj
{
public:
    virtual void Construct(); virtual void Prepare(); virtual void Update(); virtual void UpdateCameras(); virtual void Release();
    virtual void Destruct(); virtual void StartLoadingTrack(); virtual void OnQuit(); virtual void HasStageFinished(); virtual void StartReplay();
    virtual void GetHUDType(); virtual void GetRacePositionType(); virtual void GetResultsPageType(); virtual void GetTitleType(); virtual void GetAIMode();
    virtual void GetCheckpointMarkerFlags(); virtual void GetScoreModeFlags(); virtual void GetResultsPageString(); virtual void OnCrashStart(); virtual void OnPreCrashReset();
    virtual void OnPostCrashReset(); virtual void OnNonFatalCollision(); virtual void OnPropHit(); virtual void OnTakedown(); virtual void OnBoostStart();
    virtual void OnRaceCarCollision(); virtual void OnRaceCarStartNewLap(); virtual void OnWorldPrepared(); virtual void UpdateLoading(); virtual void OnPlayerCarDeath();
    virtual void OnNetworkCarDeath(); virtual void OnRaceCarFinished(); virtual void OnGameOwnerChanged(); virtual void ClearUpCrash(); virtual void PlayerCarShouldResetAtFrontOfPack();
    virtual void CarsBecomeFragileAfterBeingSlammed(); virtual void GetOfflineGameModeType();
    virtual int  Kind();                                    // slot 37 (+0x94)
    virtual void IsTurnBased(); virtual void IsCooperative();
    virtual void IsCrashBattle(); virtual void IsCrashIntroPlaying(); virtual void UseCrashBattleScoring(); virtual void GetBoostEarnScale(); virtual void IsRoadRage();
    virtual void IsCrashType(); virtual void CanRestart(); virtual void DisplayDollarValuesAboveTraffic(); virtual void DoAfterTouchNotSlowMo(); virtual void SetGameModeStatusMessageDelivered();
    virtual void SetGameModeStatusMessageArrived(); virtual void LeaveLobby(); virtual void AllowRestartButton(); virtual void CanEndEarly(); virtual void SetFirstResultsPageContinuePressed();
    virtual void SetSecondResultsPageContinuePressed(); virtual void IsUsingTakedownCamera(); virtual void GetGameModeScore(); virtual void GetTotalScore();
    virtual void AddScore(int v);                           // slot 59 (+0xEC)

    char   pad04[4];
    int    m_pad08, m_pad0C;
    char   pad10[0x72 - 0x10];
    bool   m_crashResultsSent, m_resultsSent;
};
static __forceinline CModeObj *Mode() { return (CModeObj *)((CStageBase *)g_session)->mode; }
// The stage's track, the first thing in its race set-up (CStageBase +8), as the two halves ApplyPendingProfile gets.
struct SStageTrackView { int pad00[2]; int trackLo, trackHi; };
static __forceinline const SStageTrackView *StageTrack() { return (const SStageTrackView *)g_session; }
static __forceinline int ModeKind(CModeObj *m) { return m->Kind(); }
static __forceinline void ModeAddScore(CModeObj *m, int v) { m->AddScore(v); }
// Takes `sub` off the mode's score and adds `add`. Both values must be read before the first AddScore, so they must be
// parameters by value.
static __forceinline void ModeMoveScore(int sub, int add)
{
    const CStageBase *session = (const CStageBase *)g_session;      // must be a local for the first call only
    ((CModeObj *)session->mode)->AddScore(-sub);
    ModeAddScore(Mode(), add);
}

#define g_localCrashPickups IN_OBJECT(g_world, 0x12cf34, unsigned char *)  // 0x0073B934 (inside racerPool[0])
#define g_localCrashDamage IN_OBJECT(g_world, 0x12cf24, int *)  // 0x0073B924 / 0x0073B92C / 0x0073B930 (inside racerPool[0])
#define g_localCrashMultiplier IN_OBJECT(g_world, 0x12cf2c, int *)    // 0x0073B92C
#define g_localCashBonus IN_OBJECT(g_world, 0x12cf30, int *)    // 0x0073B930
#define RACER() ((CRacer *)p->m_race)

// FUNCTION: 0x000fdba0 HandlePlayerResult
// The results of a player arrive (probably of one who has finished a crash event): gives the player a slot, copies the message into the
// record of the player's racer, adds up the score with its multiplier and, in the online crash modes, tells the profile.
// Mode() must be read anew at each use, and `n` just before m_numSlots is counted up.
void HandlePlayerResult(CNetMsgJoin *msg, int unused, CNetSession *session)
{
    if (!g_onlineStage)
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
        *(SJoinData *)&ns->m_tag = msg->data;
        msg->flags &= ~NETMSG_PENDING;
    }
    CNetPlayer *p = session->FindPlayer(id);
    strncpy(ns->name,((CNetPlayerNameView *)p)->GetName(), 0x10);
    ns->id = id;
    ns->hasResult = 1;
    if (RACER()) {
        UnpackPeer((const SPeerMsg *)&ns->m_tag, (SPeerRec *)&RACER()->progress);
        RACER()->Retire(ns->finishReason);
        if (RACER()->progress.finalScore.SwapStolenScores(false, RACER())) {
            CRacerEndBlock *e = &RACER()->progress.finalScore;
            ns->scoreChange += e->crashTotal - g_localCrashScore;
            ModeMoveScore(e->crashTotal, g_localCrashScore);
        }
        PackPeer((SPeerMsg *)&ns->m_tag, (const SPeerRec *)&RACER()->progress.finalScore);
    }
    if (ModeKind(Mode()) == 5 && Mode()->m_crashResultsSent) {
        if (g_localFinishState) {
            int v;
            switch (BreakerKind(&g_breakerState, g_localCrashPickups, ns->crashPickups)) {
            case 4:
                v = -2;
                break;
            case 5:
                v = 2;
                break;
            case 6:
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
            g_localCrashScore = BreakerScale(g_localCrashDamage, g_localCashBonus, g_localCrashMultiplier);
            ns->crashTotal = BreakerScale(ns->crashDamage, ns->cashBonus, ns->crashMultiplier);
        }
        ModeAddScore(Mode(), ns->crashTotal);
        ModeAddScore(Mode(), g_localCrashScore);
    }
    if (ModeKind(Mode()) == 4 || ModeKind(Mode()) == 5) {
        bool flag = ModeKind(Mode()) == 4 ? Mode()->m_resultsSent : Mode()->m_crashResultsSent;
        if (flag) {
            int trackLo = StageTrack()->trackLo, trackHi = StageTrack()->trackHi;
            int delta;
            if (ModeKind(Mode()) == 5)
                delta = ns->crashTotal + g_localCrashScore;
            else
                delta = g_localCrashScore;
            // must be one call after the if
            ApplyPendingProfile(&g_frontEndRequest, delta, trackLo, trackHi);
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
void HandleStartCountdown(CNetMsgPeers *msg, int unused, CNetSession *session)
{
    // MATCH_VOLATILE: only form found for the unfolded compare (forms tried listed above the function).
    if (session->m_startReceived && session->m_sessionClock >= *(const MATCH_VOLATILE float *)&session->m_startTime)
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
    if (session->m_startReceived) {
        for (int i = 0; i < 8; i++) {
            if (session->m_rankOrder[i] == list.id)
                return;
            if (session->m_rankOrder[i] == session->m_startOwner)
                break;
        }
    }
    if (list.time < session->m_sessionClock) {
        if (g_feFade.m_screen)
            g_feFade.Reset();
        g_menuFlow.m_onlineLoginToLobby.m_uploadResults = false;
        g_menuFlow.m_onlineLoginToLobby.m_returnToLobby = false;
        g_initialMenuState = 0x94414018F8506BD2ui64;
        g_menuFlow.SetState(0x94413FA737AAA797ui64, 0);
        if (g_game.mode == 5) {
            g_game.nextTask = &g_frontEnd;
            g_game.state = 6;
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
            SPeerList *dst = &p->m_peers;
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
            p->m_startMsg.type = 0xB;
            p->m_startMsg.reliable = 1;
            p->m_startMsg.flags |= NETMSG_PENDING;
        }
    next:;
    }
    session->m_startOwner = list.id;
    session->m_startTime = list.time;
    session->m_startReceived = true;
}
