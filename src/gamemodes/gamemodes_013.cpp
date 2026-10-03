// Group C mode helpers and overrides, 0x28940-0x2C070 (config/tu_split.csv tu 45): the shared
// online base (CModeCOnline), 0x3A9528 / 0x3AA240 (CModeCStated) and 0x3A98A0. Sibling TUs:
// gamemodes_009 (0x3A9280), gamemodes_011 (0x3A9EA0).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "gamemodes/modec.h"
#include "game/raceobj.h"
#include <string.h>
#include <stdlib.h>
#include "game/racers.h"
#include "vehicle/netsnapshot.h"
#include "cg1/statemachine.h"
#include "app/feloader.h"
#include "game/locks.h"

struct CFrontEndRequest;
extern CFrontEndRequest g_frontEndRequest;      // 0x00463C78
extern CStateMachine    g_frontEndFlow;         // 0x00567170 (menu-flow owner)
void __stdcall SetupFrontEnd(CFrontEndRequest *req);    // 0x00061FC0
static const CgsID kFrontEndReturnState2 = 0x94413FA737AAA797ui64;
static const CgsID kFrontEndReturnState4 = 0x94413E497BA7576Bui64;
static const CgsID kFrontEndReturnState3 = 0x943D84EEB02101E9ui64;
extern CSnapHeader *g_snapshotInHeader;         // 0x004D5144
extern void        *g_snapshotInData;           // 0x004D5148

// The player's last-heard-from time (CNetPlayer +0x4D7C, in the padding of netsession_min.h).
inline float PlayerLastSeen(const CNetPlayer *p) { return *(const float *)((const char *)p + 0x4D7C); }

// Takes the local owner's lock of one of three families (0x3FA5B4 / 0x3FA0F4 / 0x3F9DD4 and +0x10).
inline int AcquireForOwner(int *forOwner0, int *forOwner2, int *other)
{
    int owner = g_localOwnerId;
    if (owner == 0)
        return reinterpret_cast<CLock *>(forOwner0)->TryAcquire(owner);
    if (owner == 2)
        return reinterpret_cast<CLock *>(forOwner2)->TryAcquire(owner);
    return reinterpret_cast<CLock *>(other)->TryAcquire(owner);
}

// FUNCTION: 0x00028940
bool C_vt_003A9EA0::Slot63()
{
    if (m_state == 9)
        return true;
    return false;
}

// FUNCTION: 0x00028950
bool C_vt_003AA240::V01()
{
    m_state = 1;
    g_race2E1F0 = 2;
    for (int i = 0; i < 6; i++)
        m_64[i] = 100.0f;
    m_7c = 0;
    m_80 = 0;
    CStateMachine &flow = g_playerFlows[0];
    flow.Notify(0xF, 0);
    m_4c[0] = 0;
    m_4c[1] = 0;
    m_5c = false;
    m_5d = false;
    m_05 = true;
    m_selected = -1;
    return true;
}

static __forceinline float PadClamped18(CPad &pad)
{
    float v = pad.Value(18);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}

// FUNCTION: 0x00028d70
// Slot 3 (shared by four modes): while the mode is in state 6 the first player's pad leaves it.
// CPad::Button18 (0x210E0) is inlined here, Button19Press is not.
void CModeCStated::V03()
{
    if (!g_feFlag_55927E && m_state == 6) {
        CPad &pad = g_race.input.pads[g_race.input.padOfPlayer[0]];
        if (PadClamped18(pad) != 0.0f) {
            CStateMachine &flow = g_playerFlows[0];
            flow.Notify(8, 0);
            return;
        }
        if (pad.Button19Press() != 0.0f) {
            CStateMachine &flow = g_playerFlows[0];
            flow.Notify(7, 0);
        }
    }
}

// FUNCTION: 0x00028e30
void CModeCStated::OnQuit()
{
    Func_29BF0();
    m_state = 6;
}

// FUNCTION: 0x00028e50
// Slot 25 (racer pair event, ret 0x10): the mode accepts the event, then drains boost by reason.
bool C_vt_003AA240::OnV25(int kind, CCarEntity *a, CCarEntity *b, int d)
{
    bool ok = Func_29F30(kind, a, b, d);
    if (ok) {
        switch (kind) {
        case 1:
            DrainBoost(b->m_racer, (int)a->m_racer, 5);
            break;
        case 2:
            DrainBoost(b->m_racer, (int)a->m_racer, 4);
            break;
        case 3:
            DrainBoost(b->m_racer, (int)a->m_racer, 2);
            break;
        case 4:
            DrainBoost(b->m_racer, (int)a->m_racer, 3);
            break;
        case 5:
            DrainBoost(b->m_racer, (int)a->m_racer, 0);
            DetachNextPart(b->m_racer);
            break;
        case 6:
            DrainBoost(b->m_racer, (int)a->m_racer, 1);
            DetachNextPart(b->m_racer);
            break;
        }
    }
    return ok;
}

#pragma inline_depth(0)
// FUNCTION: 0x00028f10
// Slot 29: the first time a racer is flagged, a replay-less race clamps its value up to 0 and, for a
// low count, restarts the countdown at 0x86. Max (0x11510) is called out of line here, which
// inline_depth(0) reproduces; the field accesses are written out for the same reason.
void C_vt_003AA240::OnSlot29(CRacer *racer)
{
    char *r = (char *)racer;
    if (!racer->progress.retired) {
        racer->progress.retired = true;
        if (!g_race.IsShowingReplay()) {
            if (*(int *)(r + 0x1324) > 0x86) {
                if (g_race.current->mode->ScoreFlags())
                    *(int *)(r + 0x1328) = Max(0, *(int *)(r + 0x1328));
            } else {
                *(bool *)(r + 0x1205) = true;
                g_race.current->mode->ScoreFlags();
                *(int *)(r + 0x1324) = 0x86;
                *(int *)(r + 0x1328) = Max(0, *(int *)(r + 0x1328));
                *(int *)(r + 0x132C) = *(int *)&(*(CRacer **)(r + 0x133C))->progress.time;
                *(bool *)(r + 0x1204) = true;
            }
        }
    }
}
#pragma inline_depth()

// FUNCTION: 0x00028fd0
void C_vt_003AA240::V30(CRacer *racer)
{
    if (!racer->progress.retired)
        racer->progress.retired = true;
}

// FUNCTION: 0x00028ff0
// Slot 19: boost drain by the racer's effect state, a restart of an empty bar, then the effect.
void C_vt_003AA240::V19(CCarEntity *car)
{
    CRacer *racer = car->m_racer;
    if (RacerHasTarget(racer) && RacerTarget(racer))
        DrainBoost(racer, RacerTarget(racer), 7);
    else
        DrainBoost(racer, 0, 8);
    racer = car->m_racer;
    if (racer->progress.kind == 0 && !racer->progress.finished && racer->progress.boost == 0.0f)
        ModeIface(this).OnSlot29(racer);
    void *effect = RacerEffect(car->m_racer);
    if (effect)
        Func_17ACE0(effect);
}

// FUNCTION: 0x00029080 C_vt_003AA240::OnV20 (NONMATCHING extra register copy (mov ecx,eax) before the m_full store; tried: inline CBoostBar-style helper, single-bar-ref forms, racer reload forms)
// Slot 20: the car's racer drops one boost level (unless it has finished).
void C_vt_003AA240::OnV20(CCarEntity *car)
{
    if (car->m_racer->progress.kind == 0) {
        int idx = car->m_racer->progress.playerIndex;
        m_timerB[idx] = 4.0f;
        m_timerC[idx] = 4.0f;
    }
    if (!car->m_racer->progress.finished) {
        car->m_racer->progress.boostBar.m_full = false;
        CBoostBar &bar = car->m_racer->progress.boostBar;
        if (bar.m_30 > 0) {
            int level = --bar.m_30;
            bar.m_size = g_boostBarSizes[level];
            bar.m_rate = g_boostRate[level];
            bar.m_multiplier = g_boostEarningMult[level];
            bar.m_minFill = bar.m_rate * g_minBoostTime;
            if (bar.m_fill > bar.m_size)
                bar.m_fill = bar.m_size;
            bar.m_full = false;
        }
    }
    Func_197840(&car->m_racer->progress);
}

// The racer's total at +0x117C (0x296C0; +0x111C is RacerTotalA).
inline int &RacerTotalC(CRacer *racer) { return *(int *)((char *)racer + 0x117C); }

// FUNCTION: 0x000296c0
// Slot 23 (racer a, racer b; ret 8): when the first local racer is hit by a finished racer, its boost
// drops by one, then the base handles the pair; a finished racer b gives an unfinished a 2000.
void C_vt_003AA240::OnV23(CRacer *a, CRacer *b)
{
    if (a == &g_raceState.racerPool[0]) {
        if (!a->progress.finished && b->progress.finished) {
            a->progress.boost -= 1.0f;
            if (a->progress.boost < 0.0f)
                a->progress.boost = 0.0f;
            DrainBoost(a, (int)b, 7);
            ModeIface(this).OnSlot29(&g_raceState.racerPool[0]);
        }
    }
    if (!a->progress.finished && b->progress.finished) {
        if (g_race.current->mode->ScoreFlags()) {
            RacerTotalA(b) += 2000;
            RacerTotalC(b) += 2000;
        }
    }
    Func_29DF0(a, b);
}

// FUNCTION: 0x00029780
// Slot 31 (racer, event; ret 8, `this` unused): event 1 for a human racer who has not finished
// and a mode that scores awards adds a 3000 bonus to two of the racer's totals.
void C_vt_003AA240::OnEvent31(CRacer *racer, int event)
{
    if (racer->progress.kind == 0 && event == 1 && !racer->progress.finished) {
        if (g_race.current->mode->ScoreFlags()) {
            RacerTotalA(racer) += 3000;
            RacerTotalB(racer) += 3000;
        }
    }
}

// FUNCTION: 0x000297e0
int C_vt_003AA240::V10()
{
    return 9;
}

// FUNCTION: 0x000297f0
int C_vt_003AA240::Slot11()
{
    return 5;
}

// FUNCTION: 0x00029800
// ICF'd body of every `return true` override (slots 1, 35, 38-40, 42, 44-46, 48 of sixteen modes).
bool ModeReturnTrue()
{
    return true;
}

// FUNCTION: 0x00029810
// Boost drain: nothing while the racer has finished.
void C_vt_003AA240::DrainBoost(CRacer *racer, int unused, int reason)
{
    if (!racer->progress.finished)
        CGameMode::DrainBoost(racer, unused, reason);
}

// FUNCTION: 0x00029830
// Slot 60 (value = the racer index): hands out the next entry of a fixed order, counting up in
// m_7c for a human racer whose record has m_32 set (reading the table from its end), else in m_80.
int C_vt_003AA240::Slot60(int value)
{
    int order[6] = { 5, 4, 3, 0, 1, 2 };
    CRacer *racer = g_raceState.racers[value];
    const CPlayerKey *key;
    if (racer->progress.kind != 2)
        key = &g_localPlayerKey;
    else
        key = reinterpret_cast<const CPlayerKey *>((char *)racer->progress.ai + 0x4B8);
    if (key->m_32)
        return order[5 - m_7c++];
    return order[m_80++];
}

// FUNCTION: 0x000298d0
// Shared by 0x3A9528, 0x3A9EA0 and 0x3AA240 (ICF): slots 3 and 4 trade places while the session
// owner flag allows it; a different selection clears the mark.
void CModeCStated::V32(int, int selected)
{
    switch (m_state) {
    case 3:
        m_state = 4;
        break;
    case 4:
        if (g_netSession.Func_FD660())
            m_state = 3;
        break;
    }
    m_51 = false;
    if (selected != m_selected)
        m_5c = false;
}

// FUNCTION: 0x00029920
bool C_vt_003A9528::V01()
{
    m_state = 1;
    g_race2E1F0 = 2;
    CStateMachine &flow = g_playerFlows[0];
    flow.Notify(0xF, 0);
    m_4c[0] = 0;
    m_4c[1] = 0;
    m_5c = false;
    m_5d = false;
    m_05 = true;
    m_selected = -1;
    return true;
}

// FUNCTION: 0x00029ae0
void CModeCStated::V04()
{
    m_state = 0;
    g_race2E1F0 = 1;
    g_752D30 = false;
    if (!g_752D31 && !g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = true;
    }
    V00();
}

// FUNCTION: 0x00029b20
int CNetSession::GetHostId()
{
    if (m_isHost)
        return m_hostPlayerId;
    return m_lobby.GetHostPlayerId();
}

// FUNCTION: 0x00029b40
void CModeCOnline::ResetState()
{
    m_54 = -1.0f;
    m_58 = -1.0f;
    m_04 = false;
    m_50 = false;
    m_51 = false;
    m_slot[0] = -1;
    for (int i = 0; i < 8; i++) {
        m_slot[i + 1] = -1;
        g_playerOrder[i] = (unsigned char)i;
        g_playerScore[i] = 0;
    }
    m_48 = false;
    m_49 = false;
    m_4a = false;
    m_05 = false;
}

// FUNCTION: 0x00029d10
void CModeCOnline::V19(CCarEntity *car)
{
    void *effect = RacerEffect(car->m_racer);
    if (effect)
        Func_17ACE0(effect);
}

// FUNCTION: 0x00029d30 CModeCOnline::OnV20 (NONMATCHING the first m_full store folds to [racer+0x11EC] where the game computes racer+0x119C first; tried: bar pointer first, inline CBoostBar-style helper (hoists the m_30 load above the store), level read before bar pointer, re-derived bar pointers)
void CModeCOnline::OnV20(CCarEntity *car)
{
    if (car->m_racer->progress.kind == 0) {
        int idx = car->m_racer->progress.playerIndex;
        m_timerB[idx] = 4.0f;
        m_timerC[idx] = 4.0f;
    }
    car->m_racer->progress.boostBar.m_full = false;
    CBoostBar &bar = car->m_racer->progress.boostBar;
    if (bar.m_30 > 0) {
        int level = --bar.m_30;
        bar.m_size = g_boostBarSizes[level];
        bar.m_rate = g_boostRate[level];
        bar.m_multiplier = g_boostEarningMult[level];
        bar.m_minFill = bar.m_rate * g_minBoostTime;
        if (bar.m_fill > bar.m_size)
            bar.m_fill = bar.m_size;
        bar.m_full = false;
    }
    Func_197840(&car->m_racer->progress);
}

// FUNCTION: 0x0002a040
void CModeCOnline::V28()
{
    g_netSession.Func_FCE80(1);
}

// FUNCTION: 0x0002a050
void CModeCStated::V51()
{
    ResetState();
}

// g_race+0x2E1EC (0x004D538C): a CRaceObj byte, not a member in raceobj.h yet (MERGE ITEM).
inline bool &RaceFlag2E1EC() { return *((bool *)&g_race + 0x2E1EC); }

// FUNCTION: 0x0002a060
// this=ESI. Drives the online flow's "leave" handshake: m_50 requests it, and once the race flag is
// down (RaceFlag2E1EC()) the flow returns to the front end (when `finish`).
bool CModeCOnline::Func_2A060(bool request, bool finish)
{
    g_netSession.Func_FCE80(0);
    *((bool *)this + 0x5E) = request;
    if (m_50) {
        if (RaceFlag2E1EC()) {
            if (finish) {
                g_752D30 = true;
                if (g_raceClock.m_running) {
                    g_raceClock.Update();
                    g_raceClock.m_running = false;
                }
                g_frontEndFlow.SetState(kFrontEndReturnState4, 0);
                if (!CanRestart())
                    g_40FC80 = true;
            }
            m_50 = false;
            return true;
        }
    } else if (!request || *(short *)((char *)&g_race.input.pads[0] + 0x40 + g_race.input.padOfPlayer[0] * 0x188) != 0
               || (!g_race_4D0767 && !g_race_4D13B7)) {
        g_race.state = 4;
        g_752D80 = RaceFlag2E1EC() = false;
        m_50 = true;
    }
    return false;
}

// FUNCTION: 0x0002a140
bool CModeCOnline::Func_2A140()
{
    m_54 = g_timeNow;
    g_netSession.Func_FCE80(1);
    return true;
}

// FUNCTION: 0x0002a160
void CModeCOnline::Func_2A160()
{
    m_51 = false;
    g_netSession.Func_FCE80(1);
}

// FUNCTION: 0x0002a580
bool CModeCOnline::Func_2A580()
{
    g_netSession.Func_FCE80(0);
    float t = g_5A376C ? g_5A3764 : -1.0f;
    if (t != m_58)
        m_58 = t;
    if (m_58 <= g_5A3718)
        FeExitScreenWhenIdle();
    return false;
}

// FUNCTION: 0x0002ab80
// True once every player seen in the last minute has a lobby slot; then the pending block is kept.
bool Func_2AB80()
{
    g_netSession.Func_FCE80(0);
    bool ok = true;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (p && !(const_cast<float &>(g_timeNow) - PlayerLastSeen(p) > 60.0f)) {
            int id = p->id;
            if (!g_netSession.FindSlot(id))
                ok = false;
        }
    }
    if (ok) {
        g_block565064 = g_block73B8A0;
        return true;
    }
    return false;
}

// FUNCTION: 0x0002ac30
// this=ESI. Clears the lobby slots and picks as slot 0 the connected player with the best value (ties:
// lowest id), starting from the local player.
void CModeCOnline::Func_2AC30()
{
    g_netSession.Func_FCE80(0);
    for (int i = 1; i < 9; i++)
        m_slot[i] = -1;
    m_48 = false;
    m_slot[0] = g_netSession.m_localPlayerId;
    int best = g_73B938;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (p) {
            int id = p->id;
            SNetSlot *slot = g_netSession.FindSlot(id);
            if (slot->m_4C) {
                if (slot->m_40 > best) {
                    m_slot[0] = id;
                    best = slot->m_40;
                } else if (slot->m_40 == best && id < m_slot[0]) {
                    m_slot[0] = id;
                    best = slot->m_40;
                }
            }
        }
    }
    g_752D30 = true;
    if (g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = false;
    }
}

// FUNCTION: 0x0002aea0 ReceiveSnapshot (NONMATCHING memcpy loads src ESI before dst EDI in the original, dst first here; tried: plain memcpy, inline CopyIn(src,n,dst), src/dst/n locals, const src, (char*)+0 args, GetSrc() call, byte loop)
// A snapshot arrives: copy the header and the payload into the buffer and prepare it.
void ReceiveSnapshot()
{
    g_snapshot.hdr = *g_snapshotInHeader;
    memcpy(g_snapshot.data, g_snapshotInData, g_snapshot.hdr.size);
    g_snapshot.Prepare();
    unsigned end = g_snapshot.base + g_snapshot.hdr.size;
    g_snapshot.end = end;
    if (end > g_snapshot.highWater)
        g_snapshot.highWater = end;
}

// FUNCTION: 0x0002b030
// Leaves for the front end: the owner task is told (slot 37 of the mode), then the menu flow is
// switched to its state (SetState inlined).
void ReturnToFrontEndIfNeeded()
{
    if (ModeIface(g_race.current->mode).Slot37())
        SetupFrontEnd(&g_frontEndRequest);
    ChangeState(&g_frontEndFlow, kFrontEndReturnState3, 0);
}

// FUNCTION: 0x0002b0c0
// Default of slot 33 (shared by six modes): accept.
bool CGameMode::V33(int)
{
    return true;
}

// FUNCTION: 0x0002b0d0
void CModeCStated::V50(int selected, unsigned char flags)
{
    if (flags & 1) {
        m_selected = selected;
        m_5c = true;
    }
    if (flags & 2) {
        m_selected = -1;
        m_5d = true;
    }
    if (flags & 4) {
        m_selected = -1;
        m_5c = false;
    }
}

// Mark every connected player's send state as pending, stamped with the network clock.
static __forceinline void MarkPlayers(unsigned char state)
{
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayerCtl *p = reinterpret_cast<CNetPlayerCtl *>(g_netSession.m_players[i]);
        if (p && !(p->m_flags & 1)) {
            unsigned short stamp = (unsigned short)g_netClock;
            p->m_1650 = state;
            if (stamp == 0xFFFF)
                stamp = 0;
            if (p->m_flags & 2)
                p->m_flags &= ~2;
            p->m_stamp = stamp;
            p->m_1643 = 0x14;
            p->m_1642 = 1;
            p->m_flags |= 1;
        }
    }
}

// FUNCTION: 0x0002b100
void MarkPlayersPending()
{
    MarkPlayers(1);
}

// FUNCTION: 0x0002b190
void MarkPlayersPending2()
{
    MarkPlayers(2);
}

// FUNCTION: 0x0002b220
void MarkPlayersPending4()
{
    MarkPlayers(4);
}

// FUNCTION: 0x0002b2b0
// Once the mode has been told to quit (m_5d), return to the front end.
bool CModeCOnline::Func_2B2B0()
{
    if (m_5d) {
        if (g_73B8A8 == 0) {
            g_raceState.racerPool[0].Retire(2);
            SetupFrontEnd(&g_frontEndRequest);
        }
        if (g_feObject.m_screen)
            g_feObject.Reset();
        g_fe_567822 = true;
        if (g_race.mode == 5) {
            g_race.thing = &g_feLoader;
            g_race.state = 6;
        }
        g_frontEndFlow.SetState(kFrontEndReturnState2, 0);
        return true;
    }
    return false;
}

// FUNCTION: 0x0002b330
// qsort-style comparator: descending key, then descending tie-breaker.
int CompareRankEntries(const SRankEntry *a, const SRankEntry *b)
{
    if (a->m_key < b->m_key)
        return 1;
    else if (a->m_key > b->m_key)
        return -1;
    else if (a->m_tie < b->m_tie)
        return -1;
    else
        return a->m_tie > b->m_tie ? 1 : 0;
}

// FUNCTION: 0x0002b370
// qsort-style comparator: ascending float key, then ascending tie-breaker.
int CompareRankEntriesF(const SRankEntryF *a, const SRankEntryF *b)
{
    if (a->m_key < b->m_key)
        return -1;
    else if (a->m_key > b->m_key)
        return 1;
    else if (a->m_tie < b->m_tie)
        return -1;
    else
        return a->m_tie > b->m_tie ? 1 : 0;
}

// FUNCTION: 0x0002b4c0
// The local player's place: every lobby player with a slot, plus the local one, sorted by score; 7 if
// the local pair is not found.
int __stdcall Func_2B4C0(float key, int id)
{
    SRankEntryF entries[8];
    int n = 0;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (p) {
            int pid = p->id;
            SNetSlot *slot = g_netSession.FindSlot(pid);
            if (slot) {
                entries[n].m_key = slot->m_1C;
                entries[n].m_tie = p->id;
                n++;
            }
        }
    }
    entries[n].m_key = g_73B8AC;
    entries[n].m_tie = g_netSession.m_localPlayerId;
    n++;
    qsort(entries, n, sizeof(SRankEntryF), (int (__cdecl *)(const void *, const void *))CompareRankEntriesF);
    for (int i = 0; i < n; i++) {
        if (entries[i].m_key == key && entries[i].m_tie == id)
            return i;
    }
    return 7;
}

// FUNCTION: 0x0002b5c0
void C_vt_003A98A0::V00()
{
    m_state = 0;
    ResetState();
    m_60 = 0;
    m_64 = 0;
}

// FUNCTION: 0x0002b5e0
bool C_vt_003A98A0::V01()
{
    m_state = 1;
    if (m_60 == 0)
        m_60 = AcquireForOwner(&g_3FA5B4, &g_3FA0F4, &g_3F9DD4);
    if (m_64 == 0)
        m_64 = AcquireForOwner(&g_3FA5C4, &g_3FA104, &g_3F9DE4);
    ClearFlags();
    CStateMachine &flow = g_playerFlows[0];
    flow.Notify(0xF, 0);
    m_4c[0] = 0;
    m_4c[1] = 0;
    m_5c = false;
    m_5d = false;
    m_05 = true;
    m_selected = -1;
    return true;
}

// FUNCTION: 0x0002bb30
void C_vt_003A98A0::V03()
{
    if (!g_feFlag_55927E && m_state == 6 && !g_752D33) {
        CPad &pad = g_race.input.pads[g_race.input.padOfPlayer[0]];
        if (pad.Button18() != 0.0f) {
            CStateMachine &flow = g_playerFlows[0];
            flow.Notify(8, 0);
            return;
        }
        if (pad.Button19Press() != 0.0f) {
            CStateMachine &flow = g_playerFlows[0];
            flow.Notify(7, 0);
        }
    }
}

// FUNCTION: 0x0002bbb0
void C_vt_003A98A0::V04()
{
    if (g_localOwnerId == 0) {
        g_3FA5B4 = 2;
        g_3FA5C4 = 2;
    } else if (g_localOwnerId == 2) {
        g_3FA0F4 = 2;
        g_3FA104 = 2;
    } else {
        g_3F9DD4 = 2;
        g_3F9DE4 = 2;
    }
    m_60 = 0;
    m_64 = 0;
    m_state = 0;
    g_752D30 = false;
    if (!g_752D31 && !g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = true;
    }
    V00();
}

// FUNCTION: 0x0002bc30
void C_vt_003A98A0::V05()
{
    m_state = 0;
    V00();
}

// FUNCTION: 0x0002bc40
void C_vt_003A98A0::OnQuit()
{
    Func_29BF0();
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        if (g_netSession.m_players[i])
            g_netSession.m_players[i]->Func_1002F0();
    }
    g_netSession.Func_FE520();
    m_state = 6;
}

// FUNCTION: 0x0002bc90
// Slot 8 of most modes: whether the mode is armed.
bool CGameMode::V08()
{
    return m_04;
}

// FUNCTION: 0x0002bca0
int C_vt_003A98A0::V10()
{
    return 11;
}

// FUNCTION: 0x0002be10
bool C_vt_003A98A0::V09()
{
    m_state = 6;
    CStateMachine &flow = g_playerFlows[0];
    flow.Notify(0x14, 0);
    m_04 = false;
    return true;
}

// FUNCTION: 0x0002be40
bool C_vt_003A98A0::V33(int)
{
    m_11c = true;
    return false;
}

// FUNCTION: 0x0002be50
void C_vt_003A98A0::V50(int selected, unsigned char flags)
{
    if (flags & 1) {
        m_selected = selected;
        m_5c = true;
    }
    if (flags & 2) {
        m_selected = -1;
        m_5d = true;
    }
    if (flags & 4) {
        m_selected = -1;
        m_5c = false;
    }
    if (flags & 8)
        m_11f = true;
}

// FUNCTION: 0x0002be90
void C_vt_003A98A0::V49(int, int id)
{
    for (int i = 0; i < 8; i++) {
        if (m_f4[i] == id)
            break;
        if (m_f4[i] == -1) {
            m_f4[i] = id;
            m_114[i] = true;
        }
    }
}

// FUNCTION: 0x0002bed0
void C_vt_003A98A0::V51()
{
    m_6c = 0;
    m_70 = 0;
    ResetState();
}

// FUNCTION: 0x0002bee0 C_vt_003A98A0::V52 (NONMATCHING block layout: the game puts the `return true` for V62() >= laps right after the compare and shares it with the state test; tried: ||-chain, nested ifs, separate returns, char cast of g_752D33)
// Slot 52: the online game is up (connected, or a local session) and either the host or the game
// owner, and the lap count has been reached or the mode is past state 13.
bool C_vt_003A98A0::V52()
{
    if (LobbyIface().IsConnected() || g_5A3759) {
        if (g_5A375A) {
            if (!LobbyIface().IsGameOwner())
                return false;
        } else if (g_netSession.m_hostPlayerId != g_netSession.m_localPlayerId) {
            return false;
        }
        int laps = g_race.current->GetLapCount();
        if (V62() >= laps)
            return true;
        if (m_state >= 12 && m_state <= 13)
            return true;
        return g_752D33 != 0;
    }
    return false;
}

// FUNCTION: 0x0002bf70
void CModeCOnline::GetQueryValue(int, const CModeQuery *query, int *out)
{
    *out = query->m_98;
}

// FUNCTION: 0x0002bf90
void C_vt_003A98A0::ClearFlags()
{
    m_11c = false;
    m_11d = false;
    m_11e = false;
    m_11f = false;
    m_120 = false;
    m_121 = false;
    for (int i = 0; i < 8; i++) {
        m_f4[i] = -1;
        m_114[i] = false;
    }
}

// FUNCTION: 0x0002bfe0
// A racer's result arrives: forward it to the opponent's progress and remember its value per slot.
void CModeCOnline::OnRacerResult(CRacer *racer, const CRaceResult *result)
{
    SetRaceResult(result, &racer->progress.opponent->progress);
    m_4c[racer->progress.opponent->progress.slot] = RacerPoints(racer->progress.opponent);
}

// FUNCTION: 0x0002c020
void C_vt_003A98A0::V32(int, int selected)
{
    switch (m_state) {
    case 3:
        m_state = 4;
        break;
    case 4:
        if (g_netSession.Func_FD660())
            m_state = 3;
        break;
    }
    m_51 = false;
    if (selected != m_selected)
        m_5c = false;
}
