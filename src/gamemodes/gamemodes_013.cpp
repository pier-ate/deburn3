// Group C mode helpers and overrides, 0x28940-0x2C070 (config/tu_split.csv tu 45): the shared
// online base (CModeCOnline), 0x3A9528 / 0x3AA240 (CModeCStated) and 0x3A98A0. Sibling TUs:
// gamemodes_009 (0x3A9280), gamemodes_011 (0x3A9EA0).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "gamemodes/modec.h"
#include "game/raceobj.h"
#include <string.h>
#include "game/racers.h"
#include "vehicle/netsnapshot.h"
#include "cg1/statemachine.h"
#include "app/feloader.h"

struct CFrontEndRequest;
extern CFrontEndRequest g_frontEndRequest;      // 0x00463C78
extern CStateMachine    g_frontEndFlow;         // 0x00567170 (menu-flow owner)
void __stdcall SetupFrontEnd(CFrontEndRequest *req);    // 0x00061FC0
static const CgsID kFrontEndReturnState2 = 0x94413FA737AAA797ui64;
extern CSnapHeader *g_snapshotInHeader;         // 0x004D5144
extern void        *g_snapshotInData;           // 0x004D5148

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

// FUNCTION: 0x00028e30
void CModeCStated::OnQuit()
{
    Func_29BF0();
    m_state = 6;
}

// FUNCTION: 0x00028fd0
void C_vt_003AA240::V30(CRacer *racer)
{
    if (!racer->progress.retired)
        racer->progress.retired = true;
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

// FUNCTION: 0x0002b100
// Mark every connected player's send state as pending, stamped with the network clock.
void MarkPlayersPending()
{
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayerCtl *p = reinterpret_cast<CNetPlayerCtl *>(g_netSession.m_players[i]);
        if (p && !(p->m_flags & 1)) {
            unsigned short stamp = (unsigned short)g_netClock;
            p->m_1650 = 1;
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

// FUNCTION: 0x0002b5c0
void C_vt_003A98A0::V00()
{
    m_state = 0;
    ResetState();
    m_60 = 0;
    m_64 = 0;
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
