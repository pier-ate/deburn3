// Group C mode helpers and overrides, 0x28940-0x2C070 (config/tu_split.csv tu 45): the shared
// online base (CModeCOnline), 0x3A9528 / 0x3AA240 (CModeCStated) and 0x3A98A0. Sibling TUs:
// gamemodes_009 (0x3A9280), gamemodes_011 (0x3A9EA0).
#define OWN_g_snapshot            // (b6x) config/inobject_keep.txt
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

const float krScoreTime         = 3.0f;
const float krFinishedScoreTime = 7.0f;

#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "net/sessionhost.h"         // IsSessionHost (esc41)
#include "gamemodes/modec.h"
#include "game/raceobj.h"
#include "core/rdataconst.h"
#include <string.h>
#include <stdlib.h>
#include "game/racers.h"
#include "vehicle/netsnapshot.h"
#include "cg1/statemachine.h"
#include "app/feloader.h"
#include "game/locks.h"
#include "score/scoreprogress.h"
#include "core/conv.h"
#include "score/combo.h"
#include "cg1/netclock.h"
#include "core/maths.h"
#include "audio/soundmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "app/racetask.h"
#include "core/textbank.h"
#include "gamemodes/modetext.h"
#include "score/boostbar.h"
#include "audio/musicplayer.h"
#include "game/eventrequest.h"
#include "hud/hudplayer_min.h"
#include "gamemodes/statustable_aae48.h"

// The file's own constants, in the game's order (row 50 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krShortVoteTime  = 5.0f;
const float krVoteTimeout    = 10.0f;
const float krVoteTime       = 10.0f;
const float krLoadTimeout    = 60.0f;
const float krSyncTimeout    = 35.0f;
const float krResendTime     = 1.0f;
const float krPlayerLostTime = 60.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants50(float r) { return r * krSyncTimeout; }

// Link-only escape (p572): in the game's whole-program build these globals behave as aliased (the harness
// drivers escape them: the game reloads them after every store through `this`), but in the final link they are
// externs resolved to the data blob and LTCG hoists their loads. A discardable, address-taking COMDAT is
// visible to LTCG and removed by /OPT:REF, so it adds no bytes to the image.
__declspec(selectany) void *volatile g_linkEscapeModeC[] = { &g_race2E1F0, &g_752D30, &g_752D31, &g_752D80, &g_statusTable.mode };

#include "frontend/frontendrequest.h"           // g_frontEndRequest
extern class CMenuFlow g_menuFlow;  // 0x00567170
#define g_frontEndFlow IN_OBJECT(g_menuFlow, 0, CStateMachine *)  // 0x00567170 (menu-flow owner)
void __stdcall Func_61FC0(const void *request);         // 0x00061FC0 (frontend/loadscreen.cpp)
static const CgsID kFrontEndReturnState2 = 0x94413FA737AAA797ui64;
static const CgsID kFrontEndReturnState4 = 0x94413E497BA7576Bui64;
static const CgsID kFrontEndReturnState3 = 0x943D84EEB02101E9ui64;
#include "game/snapshotin.h"                    // k2x: g_snapshotIn (0x004D5144, was two globals)
#include "gamemodes/gamemode.h"

// The player's last-heard-from time (CNetPlayer +0x4D7C, in the padding of netsession_min.h).
inline float PlayerLastSeen(const CNetPlayer *p) { return *(const float *)((const char *)p + 0x4D7C); }

// CBoostBar::Add (0x17A530) as the game expands it in ResetForRace 0x29140: the same steps with the scaled
// amount in a local of its own (the game's frame has a slot for the argument and one for the scaled amount).
// f38a: the two sums as `bar.m_earned += scaled; bar.m_fill += scaled` (Add's own lines) or as
// `fill = scaled + bar.m_fill` cost 0x29140 10 / 6 and flip the m_minFill mulss operands of BOTH V20 functions
// below (this body is expanded there and removed late); keep the copies.
// i4v: BarCopy reads a value the way a by-value getter does (a copy of the scaled amount for each sum, the bar size read
// before the compare); with plain reads ResetForRace scores 18.
template <class T> static __forceinline T BarCopy(const T &v) { return v; }

static __forceinline void BarTopUp(CBoostBar &bar, float amount)
{
    if (g_game.IsShowingReplay())
        return;
    float scaled = (bar.m_bonus + bar.m_multiplier) * amount;
    CB3GameMode *mode;
    if (g_game.current && (mode = g_game.current->mode) != 0)
        scaled = mode->GetBoostEarnScale() * BarCopy(scaled);
    float fill = BarCopy(scaled);
    float earned = scaled;
    earned += bar.m_earned;
    bar.m_earned = earned;
    fill += bar.m_fill;
    bar.m_fill = fill;
    if (fill > BarCopy(bar.m_size))
        bar.m_fill = bar.m_size;
}

// Sets the bar's "keep full" flag; a bar that is now kept full is topped up by its whole size. The test reads
// the stored flag back (ResetForRace: DL stored, copied to AL, tested). With a constant false the branch is
// dead, but VC removes it late: the bar pointer keeps a second use until then, which is why the game's
// 0x29D30 has `add eax,0x119c; mov byte [eax+0x50],0` instead of a folded `[eax+0x11ec]` (f38a).
static __forceinline void BarSetFull(CBoostBar &bar, bool full)
{
    bar.m_full = full;
    if (bar.m_full)
        BarTopUp(bar, bar.m_size);
}

// --- Func_2A720 (0x2A720): the online results step (views of objects whose types are not recovered) ---
#include "fx/fxtypes.h"                 // BreakerKind / g_breakerState
#include "game/savegame.h"              // g_profile, ApplyProfile

// FUNCTION: 0x00029b20
int CNetSession::GetHostId()
{
    if (m_isHost)
        return m_hostPlayerId;
    return m_lobby.GetHostPlayerId();
}

// FUNCTION: 0x00029b40
// ResetState: CModeCOnline's own slot 0 (esc56: base vtable dead; every concrete mode's V00 and V51 call it
// qualified, so it keeps thiscall).
void CModeCOnline::V00()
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

extern float g_boostEarnBase;           // 0x003F73FC (720.0)
static const CgsID kFrontEndState030 = 0x94413EDB6B01A028ui64;
#define g_netClockBase IN_OBJECT(g_netSession, 0x30de0, int *)  // 0x005A3760 (the lobby clock base)

// FUNCTION: 0x00029bf0
// Leaving an online mode: restart the race clock, return the menu flow to its idle state, tell
// the player flow whether the mode was restartable, flag every connected player and re-base the
// network clock.
// CModeCOnline's own OnQuit (base vtable dead; every concrete mode's OnQuit calls it qualified).
void CModeCOnline::OnQuit()
{
    g_752D30 = false;
    if (!g_752D31 && !g_raceClock.m_running) {
        g_raceClock.Update();
        g_raceClock.m_running = true;
    }
    ChangeState(&g_frontEndFlow, kFrontEndState030, 0);
    CStateMachine &playerFlow = g_playerFlows[0];
    if (CanRestart())
        playerFlow.Notify(0x10, 0);
    else
        playerFlow.Notify(0x11, 0);
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *player = g_netSession.m_players[i];
        if (player)
            *(short *)((char *)player + 0x6EA) = 5;
    }
    unsigned short netClock = (unsigned short)g_netClock;
    if (netClock == 0xFFFF)
        netClock = 0;
    g_netClockBase = netClock;
    g_netSession.Func_FD400();
    g_40FC80 = false;
}

// FUNCTION: 0x00029d10
void CModeCOnline::V19(CCarEntity *car)
{
    void *effect = RacerEffect(car->m_racer);
    if (effect)
        Func_17ACE0(effect);
}

// FUNCTION: 0x00029d30 ?V20@CModeCOnline@@UAEXPAUCCarEntity@@@Z
// (f38a) The unfolded `add eax,0x119c; mov byte [eax+0x50],0` is BarSetFull(bar, false): the dead read-back of the flag is the bar pointer's second use.
void CModeCOnline::V20(CCarEntity *car)
{
    if (car->m_racer->progress.kind == 0) {
        int idx = car->m_racer->progress.playerIndex;
        m_timerB[idx] = 4.0f;
        m_timerC[idx] = 4.0f;
    }
    BarSetFull(car->m_racer->progress.boostBar, false);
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

// FUNCTION: 0x00029df0 ?V23@CModeCOnline@@UAEXPAUCRacer@@0@Z
// h10c 2 -> 0: the m_minFill product reads g_minBoostTime as CBoostBar::Reset does. Older history (h5h 21 -> 2: the
// m_minFill product loads m_rate first (the game g_minBoostTime); ~80 forms of that line (either base, both orders,
// a local, a helper, before m_multiplier) give 2, 9 or more. Older, w21a: twin 0x273F0's StepBoostLevel is our shape already (the game has ONE m_30 < 3 test, the twin two); per-table value accessors `static __forceinline float BoostSizeAt(int level)` x3 = 27, the game's edx/ecx level copies do not appear; body and frame identical except register choice: orig copies the level through edx/ecx for the rate/multiplier indices and loads the Add argument via eax (ours: eax index, ecx); tried: bar reference vs direct, local size float, bar pointer, set-level helper with level param x2, m_30 re-read as each index; suspect: each table read through its own inline accessor taking the level (the copies are inline-param copies), ours also stores m_30 after the size load; esc125: nested/sequential inline setters taking the level (23-49), `sizes[++m_30]`, an `int lvl` for all three or for the first only (all 21), a rate local (27); f38r (27 forms, 21): the scratch registers rotate, so the game's first arm has two more index temps than ours, each a copy of the one before (that is also why its other arm's Add argument is EAX, ours ECX); no copy survives in: m_30 re-read at each use (++ / + 1 / post-inc 21, through a CBoostBar & 43), level declared outside the if (21), table pointer locals (27), float value locals (27), member-address locals (23), const int & accessors (27), BarSetLevel(bar, m_30 + 1) (27), three per-table setters (27), minFill from the table (26); a chained plain copy (int / long / unsigned) is folded but reschedules the m_rate reload (49); best score 21)
// Slot 23 of the group C modes: the race-event bookkeeping, then the boost bar steps up a level
// (at the top level it is filled and an award is posted instead) and earns boost for the event.
// CBoostBar::Add (0x17A530) is inlined for the 720-unit earning, so it is written out.
void CModeCOnline::V23(CRacer *a, CRacer *b)
{
    RecordGoals((const CRaceEvent *)a, b);
    if (b->progress.boostBar.m_30 < 3) {
        // h5h: written through `bar`, the level read back through the racer: each re-read is then a copy of the
        // register (`mov edx,eax`, `mov ecx,edx`) as in the game instead of one shared index.
        CBoostBar *bar = &b->progress.boostBar;
        int lvl = ++bar->m_30;
        bar->m_size = g_boostBarSizes[lvl];
        bar->m_rate = g_boostRate[b->progress.boostBar.m_30];
        bar->m_multiplier = g_boostEarningMult[b->progress.boostBar.m_30];
        // MATCH_VOLATILE: only form loading the global first, as in CBoostBar::Reset 0x17A3C0 (RULES M5; ~110 forms without it)
        b->progress.boostBar.m_minFill = *(MATCH_VOLATILE float *)&g_minBoostTime * b->progress.boostBar.m_rate;
    } else if (!b->progress.boostBar.m_full) {
        ((CScoreCombo *)((char *)b + 0x11F4))->PostAwardC3();
        CBoostBar *bar = &b->progress.boostBar;
        bar->m_full = true;
        bar->Add(bar->m_size);
    }
    float earn = g_boostEarnBase;
    if (!g_game.IsShowingReplay()) {
        earn = (b->progress.boostBar.m_bonus + b->progress.boostBar.m_multiplier) * earn;
        CB3GameMode *mode;
        if (g_game.current && (mode = g_game.current->mode) != 0)
            earn = mode->GetBoostEarnScale() * earn;
        b->progress.boostBar.m_earned += earn;
        b->progress.boostBar.m_fill += earn;
        if (b->progress.boostBar.m_fill > b->progress.boostBar.m_size)
            b->progress.boostBar.m_fill = b->progress.boostBar.m_size;
    }
}

// FUNCTION: 0x00029f30 ?V25@CModeCOnline@@UAE_NHPAUCCarEntity@@0H@Z
// Online mode's reaction to a car-vs-car event (virtual slot 25): the event kind picks one score
// callee (1 = mutual "met" marks, 2 = racer check, 3/4 and 5/6 = trade/slam variants); false for an
// unknown kind. `this` is unused. Kind 1 returns an uninitialised result (original bug): the game
// reads the low byte of carB's dead argument slot, which is where VC homed `result`.
bool CModeCOnline::V25(int eventKind, CCarEntity *carA, CCarEntity *carB, int extra)
{
    bool result;
    switch (eventKind) {
    case 1:
        ScoreMarkMet(&carA->m_racer->progress, carB->m_racer);
        ScoreMarkMet(&carB->m_racer->progress, carA->m_racer);
        break;
    case 2:
        return Func_197EA0(carA->m_racer, carB->m_racer);
    case 3:
        return Func_197D20(carA, carB, extra, 0);
    case 4:
        return Func_197D20(carA, carB, extra, 1);
    case 5:
        return Func_197BE0(carA, false, carB, extra);
    case 6:
        return Func_197BE0(carA, true, carB, extra);
    default:
        return false;
    }
    return result;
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

// g_game+0x2E1EC (0x004D538C): a CB3Game byte, not a member in raceobj.h yet (MERGE ITEM).
inline bool &RaceFlag2E1EC() { return *((bool *)&g_game + 0x2E1EC); }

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
    } else if (!request || *(short *)((char *)&g_game.input.pads[0] + 0x40 + g_game.input.padOfPlayer[0] * 0x188) != 0
               || (!g_race_4D0767 && !g_race_4D13B7)) {
        g_game.state = 4;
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

// h17c 4 -> MATCH: the driver's PIN_FUNC(Func_2A180) dropped (it exchanged EBX / EBP). The notes below are history.
// h16c 17 -> 4 (0 in the whole-program link h16cL2: the EBX / EBP exchange is the harness's): the start time read into a local before the leader is stored (0x2A418 .. 0x2A426, -6), and the ids copied
// in two groups of four (-7; splits 1+7 .. 3+5 9-10, 5+3 .. 7+1 11). Left: EBX / EBP of the ids[2] / ids[3] copies exchanged;
// about 100 forms of the fill, the copy and the header stores.
// h15c 116 -> 17: the empty list is filled once in front of the loop (pointer walk), g_5A3768 read into a local before
// the m_58 store, the message stamp / type stored before the pending flag. Left: EBX / EBP of the ids[2] / ids[3] copies
// exchanged, the in-loop -1 copy two stores early, and the order of the last two global stores. About 650 climbed forms.
// FUNCTION: 0x0002a180 ?Func_2A180@@YG_NPAVCModeCOnline@@@Z (MATCH h17c, see above; h15c 17; h13c 129 -> 116: the payload is
// CNetPlayer::m_peers, sent from a local SPeerList whose ids are filled by one loop and copied by another; everything up to
// the send loop is equal now. Left: the game makes the four -1 copies (ECX, EDI, EBX, EBP) once in front of the loop and
// keeps self / clock / index in scratch registers. About 1,000 climbed forms. h5h: 129 holds; g_netClock escaped in the driver 163+ and three
// MATCHes of this file lost; the payload in two loops 150, as a struct copy 167. Older: f43k 157 -> 129: CONV_EXPOSE(numPlayers), the game's [esp+0x10] (stored 0x2A235, reloaded 0x2A32E); logic and convention (stack arg) match; the game keeps 3 locals in a 0xC frame, loads the clock with movzx before the Reply push (ours drops it), lays Reply before the host test with Update after it, and unrolls the ten payload stores through four -1 registers (ebx/edi/ebp/ecx); ours: 8-byte frame, Update block at the end, -1 via edx; tried: reply bool + if/else, goto-shared Reply/Update blocks, volatile mode param, int clock with ushort cast, unrolled payload stores; esc407: plain (non-volatile) mode param 166 (mode in ESI as in the game, but the frame drops to 8 and the four -1 registers vanish), `for (k = 2; k < 10; k++) payload[k] = -1` 197 (fully unrolled through one register). The game's -1 in ECX copied to EDI/EBX/EBP and EDX (stores 2..9) looks like copies of one variable, not a constant: esc543 tried `int none = -1, n3 = none, n4 = none, n5 = none;` before the loop for stores 2..9 (155, same: propagated as constants))
// Per-frame lobby step of an online group C mode: the host answers the clients' clock requests and a
// client syncs to the host, the player list is checked, and once everyone said hello (or the wait
// timed out) every player gets a start message with the common timeout. Returns whether to go on.
// f12b (155 -> 157, `volatile` parameter removed): the parameter is plain and the driver pins the function
// (PIN_FUNC, RULES f8), which gives the game's late `mov reg,[esp+..]` of mode after Func_FCE80 (ours EBX, game ESI).
// Left: the frame (game 0xC: numPlayers, self and the send loop's index in memory), the else arm's `-1.0f` store
// re-reads mode from the stack in the game, and the send loop: the game reloads g_netClock (ESI) every iteration
// (ours hoists it: its address does not escape in the harness), copies the time through XMM0 and stores -1 from
// ECX (+0x08, +0x24), EDI (+0x0C), EBX (+0x10), EBP (+0x14) and an in-loop copy EDX (+0x18..+0x20).
// Tried for the payload: a struct with int / unsigned / long / unsigned long fields and a 3-entry loop for
// +0x18 (178: one -1 register, the loop gives the game's in-loop copy); an inline Set(who, when, a, b, c, d) with
// by-value parameters (172: gives the game's movss copy of the time, still one -1 register).
bool __stdcall Func_2A180(CModeCOnline *mode)
{
    if ((LobbyIface().IsConnected() || g_5A3759) && IsSessionHost(&LobbyIface())) {
        unsigned short clock = g_netClock;
        if (clock == 0xFFFF) {
            clock = 0;
        }
        ((CNetMsgPairTable *)((char *) & g_netSession + 0x30D90))->Reply(true, g_5A3718, clock);
    } else {
        int clock = g_netClock;
        if ((unsigned short) clock == 0xFFFF) {
            clock = 0;
        }
        ((CNetClockSync *)((char *) & g_netSession + 0x30D10))->Update(&g_5A3718, clock);
    }
    g_netSession.Func_FCE80(1);
    int numPlayers = g_netSession.m_numPlayers;
    CONV_EXPOSE(numPlayers);            // f43k: numPlayers lives in [esp+0x10] (stored 0x2A235, reloaded 0x2A32E; the note above)
    int self = g_netSession.m_localPlayerId;
    if (g_5A376C) {
        int leader = g_5A3768;
        mode->m_58 = g_5A3764;
        for (int i = 0; i < NET_MAX_PLAYERS; ++i) {
            if (g_netSession.m_rankOrder[i] == leader) {
                goto waiting;
            }
            if (g_netSession.m_rankOrder[i] == self) {
                return true;
            }
        }
        return true;
    } else {
        mode->m_58 = -1.0f;
    }
waiting :
    float timeout;
    if (((char *) mode)[0x5E]) {
        timeout = 45.0f;
    } else if (mode->V38()) {
        timeout = krLoadTimeout;
    } else {
        timeout = krVoteTimeout;
    }
    int present = 0;
    for (int i = 0; i < g_netSession.m_numPlayers; ++i) {
        const CNetPlayer *peer = g_netSession.m_players[i];
        if (peer) {
            present++;
        }
    }
    if (g_netSession.m_numHello != present) {
        if (!(timeout < g_audioTime - mode->m_54)) {
            return false;
        }
    }
    if (mode->Slot44())
        mode->m_58 = g_5A3718 + krVoteTime;
    else
        mode->m_58 = g_5A3718 + krShortVoteTime;
    SPeerList start;                    // an empty id list: filled once here, copied member by member per player
    int *slot = start.ids;
    for (int k = 8; k != 0; k--)
        *slot++ = -1;
    for (int i = 0; i < numPlayers; i++) {
        CNetPlayer *player = g_netSession.m_players[i];
        if (!player) {
            continue;
        }
        SPeerList *peers = &player->m_peers;
        start.id = self;
        start.time = mode->m_58;
        peers->id = start.id;
        peers->time = start.time;
        // Two groups of four, as the game's stores show: +0x08..+0x14 come before the second group's own -1 copy (0x2A3C9).
        for (int k = 0; k < 4; k++)
            peers->ids[k] = start.ids[k];
        for (int k = 4; k < 8; k++)
            peers->ids[k] = start.ids[k];
        unsigned short clock = g_netClock;
        if (clock == 0xFFFF) {
            clock = 0;
        }
        CNetMsgHeader *msg = (CNetMsgHeader *)((char *) player + 0xBD0);
        if (msg->flags & NETMSG_STALE) {
            msg->flags &= ~NETMSG_STALE;
        }
        msg->stamp = clock;
        msg->type = 0x0B;
        msg->flags |= NETMSG_PENDING;
        msg->reliable = 1;
    }
    float when = mode->m_58;
    g_5A3768 = self;
    g_5A3764 = when;
    g_5A376C = true;
    return true;
}

// FUNCTION: 0x0002a440 ?Func_2A440@@YG_NPAVCModeCOnline@@@Z (NONMATCHING only the movzx ecx,ax widening before the Reply push; tried: int clock + cast at the call (no change); proven: MATCH with CNetMsgPairTable::Reply's stamp declared int - merge item for netclock.h + C_vt_003AC6F8.cpp + the 013 driver copy; best score 16)
// Per-frame online upkeep of a group C mode. Until the mode has flagged itself (m_51) the host side
// answers the clients' clock requests and a client syncs its clock to the host; then, when the clock
// is stable and nothing has been heard for a second, the host is pinged once. Returns whether
// the front end's flag is up and keeps m_58 in step with it.
bool __stdcall Func_2A440(CModeCOnline *mode)
{
    if (!mode->m_51) {
        if ((LobbyIface().IsConnected() || g_5A3759) && IsSessionHost(&LobbyIface())) {
            unsigned int clock = g_netClock;
            if ((unsigned short)clock == 0xFFFF) {
                clock = 0;
            }
            ((CNetMsgPairTable *)((char *)&g_netSession + 0x30D90))->Reply(true, g_5A3718, (unsigned short)clock);
        } else {
            unsigned short clock = g_netClock;
            if (clock == 0xFFFF) {
                clock = 0;
            }
            ((CNetClockSync *)((char *)&g_netSession + 0x30D10))->Update(&g_5A3718, clock);
        }
    }
    g_netSession.Func_FCE80(1);
    if (g_netSession.IsClockStable()) {
        if (const_cast<float &>(g_timeNow) - mode->m_54 > krResendTime) {
            if (!mode->m_51) {
                if (!g_netSession.IsGameOwner()) {
                    PostMsg0A((CNetMsgHeader *)((char *)g_netSession.FindPlayer(g_netSession.GetHostId()) + 0xBC0));
                    mode->m_51 = true;
                }
            }
        }
    }
    if (g_5A376C) {
        mode->m_58 = g_5A3764;
        return true;
    }
    mode->m_58 = -1.0f;
    return false;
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

// The online players' input record (g_onlinePlayers, stride 0x188): the pad it reads and the time
// a stick last moved.
struct SOnlinePad
{
    char  pad00[8];
    bool  connected;                    // +0x08
    char  pad09[0x15 - 0x09];
    bool  b15;                          // +0x15
    char  pad16[0x31 - 0x16];
    bool  b31;                          // +0x31
    char  pad32[0x74 - 0x32];
    float stick;                        // +0x74
};
struct SOnlineInputView
{
    char       pad00[4];
    SOnlinePad *pad;                    // +0x04
    char       pad08[0x184 - 8];
    float      lastActive;              // +0x184
};
#define g_screen5593E4 IN_OBJECT(g_screenMgr, 0x54, char (*)[])  // 0x005593E4 (a C_vt_003ABEEC screen; raw storage: it has virtuals)

// FUNCTION: 0x0002a5d0
// Online lobby upkeep, once per frame: refresh every racer's score timer, wake the front end when
// the active player moves a stick, and report whether every local racer has finished.
bool Func_2A5D0()
{
    CONV_ALIGN_NEED();
    g_netSession.Func_FCE80(0);
    SOnlineInputView *input = (SOnlineInputView *)&g_onlinePlayers[g_onlineActivePlayer];
    for (int racerIdx = 0; racerIdx < g_raceState.numRacers; racerIdx++) {
        CRacer *racer = g_raceState.racers[racerIdx];
        float *scoreTimer = (float *)((char *)racer + 0x1350);
        if (0.0f > *scoreTimer)
            *scoreTimer = racer->progress.finished ? krFinishedScoreTime : krScoreTime;
        ScoreUpdate(&racer->progress);
    }
    SOnlinePad *pad = input->pad;
    float stickValue = 0.0f;
    if (pad->connected) {
        stickValue = pad->stick;
        if (!pad->b31 || pad->b15)
            stickValue = 0.0f;
    }
    if (Abs(stickValue) > 0.15f)
        input->lastActive = const_cast<float &>(g_timeNow);
    if (stickValue > 0.0f && !g_feFade.m_screen) {
        *((char *)&g_soundMgr + 0x6B4D) = 1;
        *((char *)&g_raceState.racerPool[0] + 0x19BD) = 0;
        g_game.input.SetRumbleEnabled(true);
        g_game.input.rumbleOff = true;
        ((C_vt_003ABEEC *)g_screen5593E4)->Activate(true, true);
    }
    bool allFinished = true;
    for (int localIdx = 0; localIdx < g_raceState.numLocal; localIdx++) {
        if (g_raceState.racerPool[localIdx].progress.state != 3)
            allFinished = false;
    }
    if (allFinished)
        return true;
    return false;
}
struct SProfileRecord;
void __stdcall ProfileAdd(int delta, SProfileRecord *profile, int a, int b);   // 0x1B760 (include/frontend/loadscreen.h)
void __stdcall RefreshMenuLists(CFrontEndRequest *req);                        // 0x62470 (include/frontend/loadscreen.h)
struct SPeerMsg;
struct SPeerRec;
void PackPeer(SPeerMsg *m, const SPeerRec *r);          // 0x102B80 (m=EAX, r=ECX; src/net/C_vt_003AC6E8.cpp)
struct SPeerBuf { int d[14]; };                         // the 0x38-byte peer message
struct SLocalPeerRef { char pad[8]; int id; };
#define g_localPeerRef IN_OBJECT(g_world, 0x13d858, SLocalPeerRef **)  // 0x0074C258 (+8: the local player's id)

// The session's mode/link object behind g_session+0x1B8 (vtable slots 37, 57, 58, 59).
class CGmLinkView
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
    virtual int  Kind();                                // slot 37 (+0x94)
    virtual void V38(); virtual void V39();
    virtual void V40(); virtual void V41(); virtual void V42(); virtual void V43(); virtual void V44();
    virtual void V45(); virtual void V46(); virtual void V47(); virtual void V48(); virtual void V49();
    virtual void V50(); virtual void V51(); virtual void V52(); virtual void V53(); virtual void V54();
    virtual void V55(); virtual void V56();
    virtual void Send(int id, const void *block, int *out);     // slot 57 (+0xE4, ret 0xC)
    virtual int  Key();                                 // slot 58 (+0xE8)
    virtual void AddScore(int v);                       // slot 59 (+0xEC)
};
static __forceinline CGmLinkView *GmLink() { return *(CGmLinkView **)((char *)g_session + 0x1b8); }

// racerPool[0] words the end-of-race scoring reads (0x73B924.. = pool + 0x1754..0x1768).
#define POOL0(type, off) (*(type *)((char *)&g_raceState.racerPool[0] + (off)))

// The lobby slot of a peer (0 if none).
static __forceinline SNetSlot *FindPeerSlot(int id)
{
    for (int i = 0; i < g_netSession.m_numSlots; i++) {
        if (id == g_netSession.m_slots[i].id)
            return &g_netSession.m_slots[i];
    }
    return 0;
}

static __forceinline SNetSlot *FindLocalSlot()
{
    int id = g_localPeerRef->id;        // matching: its own loop, not a call of FindPeerSlot (0x2A720: 78 with one)
    for (int i = 0; i < g_netSession.m_numSlots; i++) {
        if (id == g_netSession.m_slots[i].id)
            return &g_netSession.m_slots[i];
    }
    return 0;
}

// BreakerKind and BreakerScale expanded.
static __forceinline int GmBreakerKind(unsigned char a, unsigned char b)
{
    if (a & 1)
        return 4;
    if (g_breakerState.m_4fa) {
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

static __forceinline int GmBreakerScale(int a, int mode, int b)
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

// m8s (65 forms, 21 holds; 19 found, not used): `int count = g_netSession.m_numSlots; char *ref = (char *)g_localPeerRef;` in front of `prog` and the
// search inlined over (*(int *)(ref + 8), count) gives every register of 0x2A817-0x2A855 (count EDX, ref ECX, index EAX); `int back =
// prog->f98; AddScore(-(back ? back : back))` then keeps the code behind the first AddScore. Left: the id load sinks into the loop's guard, and
// f98 is in EAX for EDX. Each way to hold the id load up (volatile, a border, equal arms) puts the count in ECX.
// FUNCTION: 0x0002a720 ?Func_2A720@@YA_NXZ (MATCH, m37x 21 -> 0: scratch register rotation, see the comment in the score block; older notes superseded)
// m13s 21 unchanged, scratch 19 (47 builds): equal arms on the slot index with a volatile id 29; the id load stays late or the registers turn (68-90).
// h19c 40 -> 21 (about 480 forms of the score block): the two racers' scores in an array, the session read before the
// slot store, the other racer's block found before the slot search. Left: the slot count / peer reference load order and
// the racer index in ECX for EAX (0x2A817-0x2A83A). With FindSlotAmong(ref->id, numSlots) after `prog` those rows agree but for
// the late id load, and EAX / EDX swap at the first AddScore instead (26).
// h12c (40 holds): g_73B938 through the end block or the racer pool 40; the id read before the slot count 53, prog early 78.
// h5h (40 holds, ~270 forms): FindSlotAmong's argument order, a flag local, prog before the search, score-move helpers.
// h2k 85 -> 40: the slot search is an inlined helper that receives the peer id and the slot count (FindSlotAmong), both
// read before the racer pointer. Left: count/ref registers (game count EDX, ref ECX), `add edi,0x16d0` ahead of the slot
// loop in the game, old/f98 in EAX/ECX (game ECX/EAX), `mov ebp,ecx` two rows late; permuter 600 s: 40.
// f10c 91 -> 85: `slot->m_44 += prog->f98 - g_73B938; int old = g_73B938;` (two reads; VC keeps the first in a
// scratch register and copies it to EBP for the second AddScore, the game's `mov ebp,ecx`; a named `old` first
// went straight to EBP). Left: old/f98 in EAX/ECX where the game has ECX/EAX, the copy two rows late, and the
// first slot search loads numSlots before the peer ref (the other two sites load the id first and match).
// esc538 98 -> 91: BEHAVIOUR FIX: the Send result and Key() go into the peer message (msg.d[11]/d[12],
// game [esp+0x40]/[esp+0x44] inside the 0x38-byte msg at [esp+0x14]) before it is copied to every player;
// the slot search compares `id == slot.id` (game `cmp esi,[ecx]`). Left: the game loads old (g_73B938) into
// ECX before f98 and copies it to EBP after the m_44 store, and loads the peer ref before numSlots; tried esc538:
// slot search before `other` (126), a named delta (91).
// Differs: the prologue to the player stamp loop and the Func_198250 call match; the slot searches and the kind
// switch match in shape but the join layout and registers differ in the scaling tail (v/a/b homes EDI/EBP/EBX vs
// ours; the early `return true` exits are laid out differently), the ProfileAdd stand-in's registers are a guess.
// Tried: old = g_73B938 first, per-arm slot->m_34 stores. Draft from the disassembly; always returns true.
// Stamps every player's peer message and ping clock, folds the local racer's Crash Breaker result into the lobby
// slot (kind -> scale -> score deltas sent through the link), then applies the pending profile. Always returns true.
bool Func_2A720()
{
    g_netSession.Func_FCE80(false);
    CGmLinkView *link = GmLink();
    int n = g_netSession.m_numPlayers;
    SPeerBuf msg;
    PackPeer((SPeerMsg *)&msg, (const SPeerRec *)&g_block73B8A0);
    int out;
    link->Send(g_netSession.m_localPlayerId, &g_block73B8A0, &out);
    msg.d[11] = out;                    // +0x2C: the send result (0x2A775: [esp+0x40] inside msg)
    msg.d[12] = link->Key();            // +0x30 (0x2A783)
    for (int i = 0; i < n; i++) {
        char *p = (char *)g_netSession.m_players[i];
        if (p) {
            *(SPeerBuf *)(p + 0xb88) = msg;
            unsigned short t = (unsigned short)g_netClock;
            if (t == 0xffff)
                t = 0;
            unsigned char f = *(unsigned char *)(p + 0xb78);
            if (f & 2) {
                f &= 0xfd;
                *(unsigned char *)(p + 0xb78) = f;
            }
            f = *(unsigned char *)(p + 0xb78);
            f |= 1;
            *(unsigned char *)(p + 0xb7b) = 0xc;
            *(unsigned short *)(p + 0xb84) = t;
            *(unsigned char *)(p + 0xb7a) = 1;
            *(unsigned char *)(p + 0xb78) = f;
        }
    }
    CRacerEndBlock *eb = (CRacerEndBlock *)&g_block73B8A0;
    if (eb->Func_198250(true, &g_raceState.racerPool[0])) {
        // m37x: computed with tools/scratchorder.py. The peer id is read before the racer index; the index is a value of its own
        // (EAX), and the session is read in place, a scratch temporary (EDX) and not a named local.
        int id = g_localPeerRef->id;
        int other = POOL0(unsigned char, 0x19bc) == 0;
        // matching: equal arms, they only take the index out of the scratch rotation (35 without)
        CRacerEndBlock *prog = (CRacerEndBlock *)((char *)g_raceState.racers[other ? other : other] + 0x16d0);
        SNetSlot *slot = FindPeerSlot(id);
        int score[2] = { g_73B938, prog->f98 };     // the first racer's and the other one's
        slot->m_44 += score[1] - score[0];
        int old = g_73B938;
        (*(CGmLinkView **)((char *)g_session + 0x1b8))->AddScore(-prog->f98);
        GmLink()->AddScore(old);
        PackPeer((SPeerMsg *)&slot->m_14, (const SPeerRec *)prog);
    }
    if (GmLink()->Kind() == 5) {
        SNetSlot *slot = FindLocalSlot();
        if (slot) {
            int kind = GmBreakerKind(POOL0(unsigned char, 0x1764), slot->m_3C);
            int m;
            switch (kind) {
            case 4:
                m = -2;
                slot->m_34 = m;
                break;
            case 5:
                m = 2;
                slot->m_34 = m;
                break;
            case 6:
                m = 4;
                slot->m_34 = m;
                break;
            default:
                m = 1;
                slot->m_34 = m;
                break;
            }
            POOL0(int, 0x175c) = m;
            g_73B938 = GmBreakerScale(POOL0(int, 0x1754), m, POOL0(int, 0x1760));   // b4x: the order the game loads them (masked in the harness)
            slot->m_40 = GmBreakerScale(slot->m_38, slot->m_34, slot->m_2C);
            GmLink()->AddScore(slot->m_40);
            GmLink()->AddScore(g_73B938);
        }
    }
    if (GmLink()->Kind() == 4 || GmLink()->Kind() == 5) {
        SNetSlot *slot = FindLocalSlot();
        if (slot) {
            CGmLinkView *m = (CGmLinkView *)*(void **)((char *)g_session + 0x1b8);
            int a = *(int *)((char *)g_session + 8);
            int b = *(int *)((char *)g_session + 0xc);
            (void)m;
            int v = GmLink()->Kind() == 5 ? slot->m_40 + g_73B938 : g_73B938;
            if (g_frontEndRequest.m_dirty) {
                SProfileRecord *profile = g_profile;
                g_frontEndRequest.m_dirty = false;
                ProfileAdd(v, profile, a, b);
                ApplyProfile(profile);
                RefreshMenuLists(&g_frontEndRequest);
            }
        }
    }
    return true;
}

// CNetSession::FindSlot (0x0FE590) as the game inlines it into 0x2AB80, 0x2AC30 and 0x2B4C0 (p587: the
// link resolves the member to the game's out-of-line copy, so the harness-visible inline body is
// repeated here; esc679: the whole-program link called the member from 0x2AB80 / 0x2AC30).
static __forceinline SNetSlot *FindSlotInline(int id)
{
    for (int j = 0; j < g_netSession.m_numSlots; j++) {
        if (id == g_netSession.m_slots[j].id)
            return &g_netSession.m_slots[j];
    }
    return 0;
}

// FUNCTION: 0x0002ab80
// True once every player seen in the last minute has a lobby slot; then the pending block is kept.
bool Func_2AB80()
{
    g_netSession.Func_FCE80(0);
    bool ok = true;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (p && !(const_cast<float &>(g_timeNow) - PlayerLastSeen(p) > krPlayerLostTime)) {
            int id = p->id;
            if (!FindSlotInline(id))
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
            SNetSlot *slot = FindSlotInline(id);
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

// FUNCTION: 0x0002ad10 ?Func_2AD10@@YA_NPAVC_vt_003A98A0@@@Z
// esc549: 210 -> MATCH. Both served-slot scans walk a pointer copied from `served` with the counter set
// first (`k = 0; s = served;`), the free slot is stored through `(m + 0x24)[k]` (another access path),
// id is read before served is formed, `done = true` before FillHeader, the receive arm last
// (`if (!flag) {..} ReceiveSnapshot(); return true;`) and the flag written once from a bool local;
// the driver's CNetPlayer::SendSnapshotStep is the real body (it was a stand-in with this on the stack).
// Online host/client snapshot hand-off (mode in EBX). A client waits for the host's snapshot and
// receives it; the host offers its snapshot to every player that has not got it yet. Returns
// true when the snapshot was received (client) or every live player has been served (host).
// The mode's +0x20 is the host's player id, +0x24 the eight ids already served, +0x48 a flag.
bool Func_2AD10(C_vt_003A98A0 *mode)
{
    char *m = (char *)mode;
    g_netSession.Func_FCE80(0);
    int hostId = *(int *)(m + 0x20);
    if (hostId != g_netSession.m_localPlayerId) {
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            CNetPlayer *p = g_netSession.m_players[i];
            if (p && p->id == hostId) {
                p = g_netSession.m_players[i];
                if (!p)
                    break;
                if (!*(bool *)(m + 0x48)) {
                    bool ok;
                    if (*((char *)p + 0x4F8) == 0)
                        ok = false;
                    else
                        ok = p->m_4FC + 1000 >= (int)g_snapshotIn.header->size;
                    *(bool *)(m + 0x48) = ok;
                    return false;
                }
                ReceiveSnapshot();
                return true;
            }
        }
    }
    bool done = true;
    g_snapshot.FillHeader();
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *p = g_netSession.m_players[i];
        if (!p)
            continue;
        if (g_audioTime - *(float *)((char *)p + 0x4D7C) > krPlayerLostTime)
            continue;
        int id = p->id;
        int *served = (int *)(m + 0x24);
        bool found = false;
        int k = 0;
        int *s = served;
        for (; k < 8; k++, s++) {
            if (id == *s) {
                found = true;
                break;
            }
            if (*s == -1)
                break;
        }
        if (found)
            continue;
        done = false;
        if (p->SendSnapshotStep(&g_snapshot, g_snapshot.data)) {
            k = 0;
            s = served;
            for (; k < 8; k++, s++) {
                if (*s == -1) {
                    ((int *)(m + 0x24))[k] = p->id;
                    break;
                }
            }
        }
    }
    if (done)
        return true;
    return false;
}

// FUNCTION: 0x0002aea0 ?ReceiveSnapshot@@YAXXZ
// (f38a MATCH, layout-sensitive: with the nested BarTopUp / BarSetFull inlines defined earlier in this TU the two loads come out in the reverse of the declaration order while the lea stays [first-loaded + second-loaded], so `size` declared before `base` gives the game's rows; without the nested helper the same source scores 1-5. Re-score this function after any change to the helpers above. History, all before f38a: only the lea's operand order: game lea [ecx+edx] (base+size), ours lea [edx+ecx]; esc187: the header through a reference `h` (h.size in both the memcpy and the sum) fixes the load order (base first) 5 -> 1, the lea order is then source-invariant: size+base, end += forms, end via member/reference, char* and int casts, a SnapSetEnd helper all 1; the real Prepare body in the driver (score.cpp 0x190220) costs 2 (memcpy src/dst homes); earlier: memcpy src/dst order fixed by escaping g_snapshotInHeader/Data in the driver; tried: size+base swap, end via member, s local, memmove; best score 1; esc271: score 5 -> 1 in the 2026-11-01 scorer: base and size as locals (base first) loads size first like the game's lea semantics (base+size) but the two loads then trade registers; ours always emits lea [second-loaded + first-loaded], the game [first + second]: hw cached first, (int)/char* casts, base-(0-size), &((char*)base)[size], forceinline SnapEnd(b,s), chained end store, highWater < end all keep that shape; esc560: still 1 after ~50 more forms + a 900 s permuter run (495 variants):
// our lea's LEFT operand is always the second-loaded value (base/size load order flipped by access path: score 5,
// lea flips with it), the game's is the first; *(char **) pointer views of base/end, forceinline SnapReceive(ref|ptr)
// helpers, base/size/hdr references, raw-offset reads, condition shapes (bool/`!= 0`/always-true `&local` guards:
// the esc560 lever of 0x115FC0/0x1298B0), Prepare's result used, a Prepare stand-in that also writes hdr.size: all 1 or 5;
// esc660, 19 more: base and/or size copied as 4-byte aggregates or by memcpy into locals (the 0x18510 lever) give
// `mov; mov; add eax,ecx` (7-9: the 3-register lea needs both values forwarded), the sum written twice or three
// times (9), member-only forms, an aggregate end, a char* base indexed by size, highWater in a local: all 1)
// w49f: `g_snapshot.base + h.size` straight into `end` (no base/size locals, h.size in the sum): still 1. The loads
// are base then size in both; the game's lea is [base+size], ours [size+base] whatever the source order; fullscore
// says the whole-program link scores 6 (worse), so no harness repair to chase.
// k1: the load pair of the memcpy is a symbol-pad tie (tools/padscan.py: 0 at 2 of 3 pads); 12 forms leave the same pads.
// A snapshot arrives: copy the header and the payload into the buffer and prepare it.
void ReceiveSnapshot()
{
    CSnapHeader &h = g_snapshot.hdr;
    h = *g_snapshotIn.header;           // k2x: g_game members (see game/snapshotin.h): 2 -> 0 in the whole-program link
    memcpy(g_snapshot.data, g_snapshotIn.data, h.size);
    g_snapshot.Prepare();
    unsigned size = g_snapshot.hdr.size;
    unsigned base = g_snapshot.base;
    unsigned end = base + size;
    g_snapshot.end = end;
    if (end > g_snapshot.highWater)
        g_snapshot.highWater = end;
}

// The session object's snapshot mirror (g_session = 0x004D5370): the part 0x2AF10 touches.
struct CSessionSnapView
{
    char       pad00[8];
    int        f08, f0c;                // +0x08 the snapshot's f18/f1c
    CSnapRacer racers[kMaxRacers];      // +0x10
    char       pad40[0x78 - 0x40];
    int        flags[kMaxRacers];       // +0x78 per-racer flag (sign-extended)
    char       pad90[0xA8 - 0x90];
    int        numLocal;                // +0xA8
    int        numRemote;               // +0xAC
    int        fB0;                     // +0xB0
};

// The 8-byte ids of the snapshot header and the session mirror (f18/f1c, f08/f0c, a racer's a/b pair) are
// compared and copied as 64-bit integers (esc662): `mov r1,[a.lo]; mov r2,[b.lo]; cmp r1,r2; jne;
// mov r1,[a.hi]; cmp r1,..` is VC's `__int64 !=`, not two int compares joined with ||.
#define SNAPID(p) (*(__int64 *)(p))
// FUNCTION: 0x0002af10 SyncSnapshotToSession
// h8p 90 -> 0: `changed` is a plain bool (the CONV_EXPOSE was wrong), set first in every arm; numLocal read before numRemote;
// if / else for the state. Notes from before the match: `changed` as char / through a pointer / a helper 90; loop bound `s->numLocal` 89, and 90 even without the CONV_EXPOSE. Older: f43k 107 -> 90: CONV_EXPOSE(changed), the game's byte slot [esp+0xb] (stores 0x2AF36 / 0x2AF4F / 0x2AF8A; CONV_EXPOSE_BYTE did not help); esc662 108 -> 107, and the volatile flag is gone: the ids as __int64 (SNAPID) give the game's compare/copy shapes in both places (the header id: lo of both sides loaded, hi against memory, lo store reusing the register, hi reloaded; the loop: snapshot id indexed [eax*8+abs] into two registers, session side walked, stores lo, hi, flag) and the plain bool still lives in the stack byte. ALL that is left is one web: ours makes an EBX zero register (xor ebx,ebx; push ebx; mov [..],bl; cmp [..],ebx) and keeps numLocal in EBP, the game has no zero register (push 0 / immediate stores, `mov esi,[s+0xb0]; test esi,esi`, `mov al,[752D31]; test al,al`) and numLocal in EDX with the temps in ESI/EAX. Diagnostic builds: the zero register goes away when either `s->fB0 = 0` or `g_752D30 = false` stores a non-zero (score 96 / 83), not with push 1, i from 1 or `1 != s->fB0`. Same 107: `const int n` copy of the bound, `numLocal > i`, decl order swaps, long counts, changed declared first, `|| s->fB0`, continue form, `? :` state with the plain bool 110. Worse: an `__int64 id` local in the loop (146-155), walkers for the session side (137), guarded do-while (116), header id through a local (140), unsigned i (112). Lower score but wrong loop shape (kept out): only the header id as __int64 with the old two-int loop 93; loop bound re-read from s->numLocal / the snapshot 91 / 96. Before esc662: orig keeps numLocal=EDX/numRemote=EAX, indexes the snapshot arrays by EAX*8 and walks only the session pointers, and builds state as sete/lea; tried: plain bool, volatile bool, cached numLocal/numRemote/f18, !changed ?: / 10+2*!changed / if-else state, reversed compares.
// esc385: BEHAVIOUR FIX f18 is a full int (the game compares and stores the dword at 0x64B2A0; the old
// `unsigned short` local truncated it): 106 -> 108. Session walked by pointer locals `r`/`fl` with the
// snapshot indexed by i (a/b in int locals, stores a, b, changed, flag) gives the game's [eax*8+abs]
// snapshot indexing and lea esi/add ecx walkers, but adds an EBX zero register over the whole function
// (push 0, changed=false, fB0, the guard, g_752D30...): 150, 142 with the walkers in the for-init. Kept the
// indexed form.)
// Mirrors the buffered snapshot's header into the session; whatever changed decides the race state
// (10 = changed, 12 = unchanged). The race clock is restarted on the way out.
void SyncSnapshotToSession()
{
    g_netSession.Func_FCE80(0);
    CSessionSnapView *s = (CSessionSnapView *) g_session;
    int numLocal = g_snapshot.hdr.numLocal;
    int numRemote = g_snapshot.hdr.numRemote;
    bool changed = false;
    if (s->numLocal != numLocal || s->numRemote != numRemote || 0 != s->fB0) {
        changed = true;
        s->numLocal = numLocal;
        s->numRemote = numRemote;
        s->fB0 = 0;
    }
    if (SNAPID(&s->f08) != SNAPID(&g_snapshot.hdr.f18)) {
        changed = true;
        SNAPID(&s->f08) = SNAPID(&g_snapshot.hdr.f18);
    }
    for (int i = 0; i < numLocal; i++) {
        if (SNAPID(&s->racers[i]) != SNAPID(&g_snapshot.hdr.racers[i]) || s->flags[i] != g_snapshot.hdr.racerFlag[i]) {
            changed = true;
            SNAPID(&s->racers[i]) = SNAPID(&g_snapshot.hdr.racers[i]);
            s->flags[i] = g_snapshot.hdr.racerFlag[i];
        }
    }
    g_752D30 = false;
    if (!g_752D31) {
        if (!g_raceClock.m_running) {
            g_raceClock.Update();
            g_raceClock.m_running = true;
        }
    }
    if (changed)
        g_game.state = 10;
    else
        g_game.state = 12;
}

// FUNCTION: 0x0002b030
// Leaves for the front end: the owner task is told (slot 37 of the mode), then the menu flow is
// switched to its state (SetState inlined).
void ReturnToFrontEndIfNeeded()
{
    if (ModeIface(g_game.current->mode).Slot37())
        Func_61FC0(&g_frontEndRequest);
    ChangeState(&g_frontEndFlow, kFrontEndReturnState3, 0);
}

// FUNCTION: 0x0002b0c0
// Default of slot 33 (shared by six modes): accept.
bool CB3GameMode::V33(int)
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
            Func_61FC0(&g_frontEndRequest);
        }
        if (g_feFade.m_screen)
            g_feFade.Reset();
        g_menuFlow.m_state630.m_82 = true;
        if (g_game.mode == 5) {
            g_game.thing = &g_frontEnd;
            g_game.state = 6;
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

static __forceinline int CallSlot58(CB3GameMode *mode)
{
    return mode->V58();
}

// FUNCTION: 0x0002b3b0
// (formerly not matching:  loop roles swapped: orig keeps the player in ESI and the entry pointer in EBX, ours the reverse; block layout, FindSlot inline and the sort/search tail match; tried: hoisted pid local, pid reuse for tie, explicit entry pointer, player pointer declared outside the loop, key local)
// Returns the 0-based place of (score, playerId) among the lobby sorted by descending score:
// each lobby player's score (the slot's value, or the local score table's when it has none)
// plus the local game mode's own. Returns 7 if the pair isn't found.
int __stdcall Func_2B3B0(int score, int playerId)
{
    SRankEntry entries[8];
    int count = 0;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *player = g_netSession.m_players[i];
        if (player) {
            int pid = player->id;
            SNetSlot *slot = FindSlotInline(pid);
            if (!slot) {
                entries[count].m_key = g_playerScore[i];
            } else {
                entries[count].m_key = slot->m_44;
                if (entries[count].m_key < 0) {
                    entries[count].m_key = g_playerScore[i];
                }
            }
            entries[count].m_tie = player->id;
            count++;
        }
    }
    entries[count].m_key = CallSlot58(g_game.current->mode);
    entries[count].m_tie = g_netSession.m_localPlayerId;
    count++;
    qsort(entries, count, sizeof (SRankEntry), (int(__cdecl *)(const void *, const void *)) CompareRankEntries);
    for (int place = 0; place < count; place++) {
        if (entries[place].m_key == score) {
            if (entries[place].m_tie == playerId) {
                return place;
            }
        }
    }
    return 7;
}

// FUNCTION: 0x0002b4c0
// Returns the local player's place: every lobby player with a slot, plus the local one, is sorted by
// score and the entry matching (score, playerId) is looked up; 7 if the pair is not found.
int __stdcall Func_2B4C0(float score, int playerId)
{
    SRankEntryF entries[8];
    int count = 0;
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *player = g_netSession.m_players[i];
        if (player) {
            int id = player->id;
            SNetSlot *slot = FindSlotInline(id);
            if (slot) {
                entries[count].m_key = slot->m_1C;
                entries[count].m_tie = player->id;
                count++;
            }
        }
    }
    entries[count].m_key = g_73B8AC;
    entries[count].m_tie = g_netSession.m_localPlayerId;
    count++;
    qsort(entries, count, sizeof(SRankEntryF), (int (__cdecl *)(const void *, const void *))CompareRankEntriesF);
    for (int place = 0; place < count; place++) {
        if (entries[place].m_key == score && entries[place].m_tie == playerId)
            return place;
    }
    return 7;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
unsigned char g_playerOrder[8] = { 0, 1, 2, 3, 4, 5, 6, 7 }; // 0x003C84C0
int g_playerScore[8] = { 0 };                            // 0x004A1CD4
