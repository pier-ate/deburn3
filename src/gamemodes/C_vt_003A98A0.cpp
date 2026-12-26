// C_vt_003A98A0: the game's source file of row 51 of config/xcu/header_profiles.csv. Part of gamemodes_013.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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

const float krStartCountdown = 30.0f;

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

// The file's own constants, in the game's order (row 51 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants51(float r) { return r * krStartCountdown; }

// Original data by address: the session pointer (0x4D5370) and the breaker scale word (0x73B938).

// The online pad record's short at +0x42 (g_onlinePlayers[active], stride 0x188), cleared on entry to the
// "front end ready" state of the online state machines.
static __forceinline void ClearOnlinePadShort()
{
    *(short *)((char *)&g_onlinePlayers[g_onlineActivePlayer] + 0x42) = 0;
}
#include "frontend/frontendrequest.h"           // g_frontEndRequest
extern class CMenuFlow g_menuFlow;  // 0x00567170
#define g_frontEndFlow IN_OBJECT(g_menuFlow, 0, CStateMachine *)  // 0x00567170 (menu-flow owner)
static const CgsID kFrontEndReturnState2 = 0x94413FA737AAA797ui64;
#include "game/snapshotin.h"                    // k2x: g_snapshotIn (0x004D5144, was two globals)
#include "gamemodes/gamemode.h"

// Takes the local owner's lock of one of three families (0x3FA5B4 / 0x3FA0F4 / 0x3F9DD4 and +0x10).
inline int AcquireForOwner(int *forOwner0, int *forOwner2, int *other)
{
    int owner = g_statusTable.mode;
    if (owner == 0)
        return reinterpret_cast<CLock *>(forOwner0)->TryAcquire(owner);
    if (owner == 2)
        return reinterpret_cast<CLock *>(forOwner2)->TryAcquire(owner);
    return reinterpret_cast<CLock *>(other)->TryAcquire(owner);
}
#include "fx/fxtypes.h"                 // BreakerKind / g_breakerState
#include "game/savegame.h"              // g_profile, ApplyProfile

// CNetPlayer's slot 2 returns the player's name (the class declares no virtuals).
class CNetPlayerNameView
{
public:
    virtual void S0();
    virtual void S1();
    virtual const char *Name();
};
void FormatWithText(const CUtf8Text &name, UTF16 *dst, const UTF16 *fmt);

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
        m_60 = AcquireForOwner(&g_statusTable.m_rec8e4[1].busy, &g_statusTable.m_rec424[1].busy, &g_statusTable.m_rec104[1].busy);
    if (m_64 == 0)
        m_64 = AcquireForOwner(&g_statusTable.m_rec904.busy, &g_statusTable.m_rec424[2].busy, &g_statusTable.m_rec104[2].busy);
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

// m8s (31 forms; 7 found, not used): `value = V62(); int laps = mode->GetLapCount(); int v = *(MATCH_VOLATILE int *)&value; BLOCK_BORDER(laps) if (v >=
// laps)` splits the compare as in the game and fixes the loop-head pad. Left: the store of value comes two rows early. It looks like a
// register variable the game spills: a separate `int ahead` takes EDI from the constant 0xB (72).
// m9s 18 -> MATCH (39 builds in both batches): m8s's form, the vtable read into a local in front of the store (8), and equal arms on
// the snapshot count in state 6, which turn EAX / ECX there. The older notes below describe the way there.
// FUNCTION: 0x0002b690 (older notes: h19c: 18 after 18 forms of the lap compare (arrays, references, inline tests). h16c: 18 after 12 forms that store or read `value` through aggregates, AssignRef and
// reference helpers. h10c: 18 after 15 forms of the lap test as inlines / a 4-byte view of value; f5c 34 -> 18: the game's frame has ONE slot ([esp+0x10]) that holds both the
// V62() result here and state 6's query result (whose address is taken: 0x2B910), so both are one function-scope
// `int value`: memory-resident without volatile, with `mode` read first (ESI, before the V62 call) and the 0xB /
// 0xF constants kept in EDI / EBX. Left (3 rows + the loop-head pad that follows the size): the game stores the
// result after `mov edx,[esi]; mov ecx,esi` and reloads it (`mov ecx,[esp+0x10]; cmp ecx,eax`), ours stores at
// once and folds `cmp [esp+0x10],eax`; all 18: `!(value < laps)`, a laps local, `(value = V62()) >= ..`, a copy
// of value read after GetLapCount, the store through `int *`; `laps <= value` 20, `value - laps >= 0` 31, the
// inverted if 119, `int ahead = V62(); value = ahead` 81; a separate `int ahead` with mode first takes EDI (72;
// also as a (laps, mode) helper in three forms), a `const int &` helper reads mode after the call (34).
// f38a: a forceinline `LapsReached(value, mode->GetLapCount())` with (int, int) or (const int &, const int &)
// parameters: 18, same rows.
// Earlier: esc606: 39 -> 34: the FE4D0 stand-in now has the game's convention (this=EAX,
// full on the stack, ret 4; the old loop body kept `this` in EBP, which LTCG cannot pass in a register, so it went
// on the stack) and case 10 stores m_11d before m_11c (as case 9); tried esc606: `CLink *mode = g_game.current;`
// after the m_121 store (ESI = mode as the game, but `ahead` then takes EDI and the hoisted 0xB constant is lost:
// 72), `V62() >= mode->GetLapCount()` / `mode->GetLapCount() <= V62()` (VC calls GetLapCount first: 36/38);
// esc534: 75 -> 58 with the player count read once before the Post loop (the
// game keeps it in EDI); left: the game loads g_game.current into ESI BEFORE the V62() call and spills V62's
// result (tried: `CLink *mode = g_game.current;` first, 206: the whole switch lost its hoisted 0xF/0xB constants;
// `GetLapCount() <= V62()`, 62), the loop-head pad (mov edi,edi vs ours jmp+lea+nop, follows the size before it),
// and Func_FE4D0 (this=EAX) / Func_2AD10 (mode=EBX) come out stack-only in ours (CONV_STACK(full) on the
// FE4D0 stand-in: no change). Older: first-cut (same shape as 0x284E0) body, not diffed in detail: the game hoists the constants 0xF/0xB/1 into ESI/EBX across the switch (cmp eax,esi at entry; mov ebx,1 shared by Func_2A060 args, flag stores and the g_73B8A8 compare) where ours uses immediates; tried: plain switch only)
// The mode's state machine (per frame; this class keeps its state at +0x68). States: 0 start, 1 music up,
// 2 net clock, 3/4 owner/guest sync, 5 idle lobby, 6 racing, 7 front end ready, 9 snapshot header,
// 10 snapshot received, 12 wait for the guests, 13 leave, 14 load the next screen, 15 done.
void C_vt_003A98A0::V02()
{
    // One function-scope local serves both the lap count reached (state 11 check) and the query result of
    // state 6: its address is taken there, so it lives in the frame's only slot ([esp+0x10]) in both uses.
    int value;
    g_netSession.Func_FCE80(0);
    if (m_state == 15) {
        return;
    }
    if (Func_2AB80()) {
        m_11e = true;
    }
    if (m_11f) {
        m_state = 13;
    } else if (m_49 && !m_120 && m_state != 11 && m_11e) {
        m_120 = true;
        Func_2AC30();
        m_state = 10;
    } else if (m_4a && !m_121) {
        if (m_state != 11) {
            m_121 = true;
            CLink *mode = g_game.current;
            // m9s: the game reads the mode's vtable, stores the lap count reached, calls GetLapCount (slot 6) and
            // reads the count back for the compare. Only this spelling gives that order; the #else is the meaning.
#if defined(_M_IX86) && _MSC_VER < 1400
            int reached = V62();
            void **vt = *(void ***)mode;
            value = reached;
            int laps = ((int (__fastcall *)(CLink *))vt[6])(mode);
            int stored = *(MATCH_VOLATILE int *)&value;
            BLOCK_BORDER(laps_read)
            if (stored >= laps) {
#else
            value = V62();
            if (value >= mode->GetLapCount()) {
#endif
                m_state = 14;
            } else if (g_netSession.IsGameOwner()) {
                int n = g_netSession.m_numPlayers;
                for (int i = 0; i < n; i++) {
                    CNetPlayer *p = g_netSession.m_players[i];
                    if (p) {
                        ((CNetMsgCarEvent *)((char *) p + 0x1640))->Post(8);
                    }
                }
                m_state = 12;
                return;
            }
        }
    }
    switch (m_state) {
    case 0 :
        m_state = 1;
        break;
    case 1 :
        g_musicPlayer.SetModeOol(4);
        if (Func_2A060(false, true)) {
            m_11d = false;
            m_11c = false;
            m_state = 2;
        }
        break;
    case 2 :
        g_musicPlayer.SetModeOol(5);
        if (Func_2A140()) {
            if (!g_noFrontEndReturn) {
                ++m_6c;
            }
            Func_2A160();
            m_state = g_netSession.IsGameOwner() ? 3 : 4;
        }
        break;
    case 3 :
        if (Func_2A180(this)) {
            m_state = 5;
        }
        break;
    case 4 :
        if (Func_2A440(this)) {
            m_state = 5;
        }
        break;
    case 5 :
        Func_2A580();
        break;
    case 6 :
        {
            if (m_11d) {
                if (m_11c) {
                    g_raceState.racerPool[0].Retire(6);
                }
            } else if (g_hudHidden) {
                m_11d = true;
            }
            // m9s: equal arms: no instruction, the count goes to EAX and the limit to ECX as in the game.
            bool snapshotDone = g_noFrontEndReturn && (this ? g_snapshot.f7c : g_snapshot.f7c) + 4 >= g_snapshot.f80;
            if (!Func_2A5D0() && !snapshotDone) {
                Func_2B2B0();
                return;
            }
            if (!g_noFrontEndReturn) {
                GetQueryValue(g_netSession.m_localPlayerId, (const CModeQuery *) & g_block73B8A0, &value);
                ModeIface(this).Slot59(value);
            }
            if (g_73B8A8 == 1) {
                CStateMachine &flow = g_playerFlows[0];
                flow.Notify(0x12, 0);
                *((char *) & g_raceState.racerPool[0] + 0x27D9) = 1;
            }
            ReturnToFrontEndIfNeeded();
            m_state = 7;
            break;
        }
    case 7 :
        ClearOnlinePadShort();
        if (g_noFrontEndReturn || Func_2A720()) {
            m_state = 9;
        }
        break;
    case 9 :
        g_snapshot.FillHeader();
        SyncSnapshotToSession();
        m_state = 11;
        m_11d = false;
        m_11c = false;
        break;
    case 10 :
        if (Func_2AD10(this)) {
            SyncSnapshotToSession();
            m_state = 11;
            m_11d = false;      // esc606: m_11d first, as case 9 (the game's store order)
            m_11c = false;
        }
        break;
    case 12 :
        {
            {
                bool all = true;
                for (int i = 0; i < g_netSession.m_numPlayers; ++i) {
                    CNetPlayer *p = g_netSession.m_players[i];
                    if (p) {
                        if (!p->m_dropped) {
                            bool found = false;
                            for (int k = 0; 8 > k; k++) {
                                if (m_f4[k] == p->id) {
                                    found = true;
                                    break;
                                }
                                if (m_f4[k] == -1) {
                                    break;
                                }
                            }
                            if (!found) {
                                all = false;
                            }
                        }
                    }
                }
                if (all) {
                    m_state = V62() >= g_game.current->GetLapCount() ? 14 : 13;
                }
            }
            break;
        }
    case 13 :
        g_netSession.Func_FCB90();
        g_feFade.CloseScreen();
        g_netSession.Func_FE410();
        g_netSession.Func_FE4D0(false);
        g_eventRequest.Start();
        m_state = 15;
        break;
    case 14 :
        g_feFade.CloseScreen();
        g_game.Set2f0(&g_frontEnd);
        g_frontEndFlow.SetState(kFrontEndReturnState2, 0);
        m_state = 15;
        break;
    }
}

// FUNCTION: 0x0002bb30
void C_vt_003A98A0::V03()
{
    if (!g_feFade.m_19fe && m_state == 6 && !g_noFrontEndReturn) {
        CPad &pad = g_game.input.pads[g_game.input.padOfPlayer[0]];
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
    if (g_statusTable.mode == 0) {
        g_statusTable.m_rec8e4[1].busy = 2;
        g_statusTable.m_rec904.busy = 2;
    } else if (g_statusTable.mode == 2) {
        g_statusTable.m_rec424[1].busy = 2;
        g_statusTable.m_rec424[2].busy = 2;
    } else {
        g_statusTable.m_rec104[1].busy = 2;
        g_statusTable.m_rec104[2].busy = 2;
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
    g_netSession.ResetSlots();
    m_state = 6;
}

// FUNCTION: 0x0002bc90
// Slot 8 of most modes: whether the mode is armed.
bool CB3GameMode::V08()
{
    return m_04;
}

// FUNCTION: 0x0002bca0
int C_vt_003A98A0::V10()
{
    return 11;
}

// FUNCTION: 0x0002bcb0 ?V17@C_vt_003A98A0@@UAEPBGXZ
// Slot 17: returns the status line for the online lobby's current state: a fixed text-bank string, or
// the "<name> is choosing" line formatted into the mode's text buffer (+0x74).
const UTF16 *C_vt_003A98A0::V17()
{
    switch (m_state) {
    case 9:
        return g_textBank->strings[0x10A0 / 4];
    case 10: {
        CNetPlayer *player = g_netSession.FindPlayer(m_slot[0]);
        bool allReady;
        if (player) {
            allReady = *(bool *)((char *)player + 0x4F8);
        } else {
            allReady = true;
            for (int i = 0; i < g_netSession.m_numPlayers; i++) {
                CNetPlayer *other = g_netSession.m_players[i];
                if (other && !*((char *)other + 0x4F5))
                    allReady = false;
            }
        }
        if (allReady)
            return g_textBank->strings[0x10A4 / 4];
        return g_textBank->strings[0x1518 / 4];
    }
    default:
        if (!g_4D538C)
            return g_textBank->strings[0x10A8 / 4];
        if (m_120) {
            CUtf8Text playerName;
            if (m_slot[0] == g_netSession.m_localPlayerId) {
                const UTF16 *format = g_textBank->strings[0xBB8 / 4];
                playerName.text = (const char *)&g_localPlayerKey;
                FormatWithText(playerName, (UTF16 *)&m_pad74, format);
            } else {
                CNetPlayer *player = g_netSession.FindPlayer(m_slot[0]);
                if (player) {
                    playerName.text = ((CNetPlayerNameView *)player)->Name();
                    FormatWithText(playerName, (UTF16 *)&m_pad74, g_textBank->strings[0xBB8 / 4]);
                } else {
                    *(UTF16 *)&m_pad74 = 0;
                }
            }
            return (UTF16 *)&m_pad74;
        }
        return g_textBank->strings[0x950 / 4];
    }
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

// FUNCTION: 0x0002bee0 ?V52@C_vt_003A98A0@@
// Slot 52: the online game is up (connected, or a local session) and either the host or the game
// owner, and the lap count has been reached or the mode is past state 13.
bool C_vt_003A98A0::V52()
{
    if (LobbyIface().IsConnected() || g_5A3759) {
        if (g_fe_5A375A) {
            if (!LobbyIface().IsGameOwner())
                return false;
        } else if (g_netSession.m_hostPlayerId != g_netSession.m_localPlayerId) {
            return false;
        }
        int laps = g_game.current->GetLapCount();
        if (V62() >= laps)
            return true;
        if (m_state >= 12 && m_state <= 13)
            return true;
        if (g_noFrontEndReturn)
            return true;
        return false;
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
        if (g_netSession.IsGameOwner())
            m_state = 3;
        break;
    }
    m_51 = false;
    if (selected != m_selected)
        m_5c = false;
}
// ==== end of data ====

// ---- gamemodes_014.cpp until q2x (tools/filemerge.py) ----
// FUNCTION: 0x0002c070
// Slot 63.
bool C_vt_003A98A0::Slot63()
{
    if (m_state == 8)
        return true;
    return false;
}

// ---- gamemodes_015.cpp until q2x (tools/filemerge.py) ----
// FUNCTION: 0x0002c080
void FormatWithText(const CUtf8Text &name, UTF16 *dst, const UTF16 *fmt)
{
    CWideText text(name);
    WStrFormat(dst, fmt, text.Get(), 0, 0, 0);
}
