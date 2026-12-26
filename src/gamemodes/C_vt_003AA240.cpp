// C_vt_003AA240: the game's source file of row 48 of config/xcu/header_profiles.csv. Part of gamemodes_013.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
// Group C mode helpers and overrides, 0x28940-0x2C070 (config/tu_split.csv tu 45): the shared
// online base (CModeCOnline), 0x3A9528 / 0x3AA240 (CModeCStated) and 0x3A98A0. Sibling TUs:
// gamemodes_009 (0x3A9280), gamemodes_011 (0x3A9EA0).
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
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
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
#include "frontend/frontendrequest.h"           // g_frontEndRequest
#define g_frontEndFlow IN_OBJECT(g_menuFlow, 0, CStateMachine *)  // 0x00567170 (menu-flow owner)
#include "game/snapshotin.h"                    // k2x: g_snapshotIn (0x004D5144, was two globals)
#include "gamemodes/gamemode.h"

static __forceinline float PadClamped18(CPad &pad)
{
    float v = pad.Value(18);
    if (v > 1.0f)
        v = 1.0f;
    return v;
}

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

// The session object's slot 6 (+0x18): the number the start timers are scaled by.
struct CSessionSlot6View
{
    virtual void S00(); virtual void S01(); virtual void S02(); virtual void S03();
    virtual void S04(); virtual void S05();
    virtual int  Slot06();
};

// The racer's total at +0x117C (0x296C0; +0x111C is RacerTotalA).
inline int &RacerTotalC(CRacer *racer) { return *(int *)((char *)racer + 0x117C); }
#include "fx/fxtypes.h"                 // BreakerKind / g_breakerState
#include "game/savegame.h"              // g_profile, ApplyProfile

// The session's task object (g_session + 0x1B8), seen only through slot 16 (+0x40).
struct CSessionTaskView
{
    virtual void S00(); virtual void S01(); virtual void S02(); virtual void S03();
    virtual void S04(); virtual void S05(); virtual void S06(); virtual void S07();
    virtual void S08(); virtual void S09(); virtual void S10(); virtual void S11();
    virtual void S12(); virtual void S13(); virtual void S14(); virtual void S15();
    virtual int  Slot16();
};

static inline CSessionTaskView *SessionTask()
{
    return *(CSessionTaskView **)((char *)g_session + 0x1B8);
}

// FUNCTION: 0x00028950
bool C_vt_003AA240::V01()
{
    m_state = 1;
    g_race2E1F0 = 2;
    for (int i = 0; i < 6; i++)
        m_64[i] = g_k3A2928;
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

// FUNCTION: 0x000289d0 ?V02@C_vt_003AA240@@UAEXXZ
// Per-frame state machine of the online race mode (state at +0x60): 0 start, 1 music up,
// 2 net clock, 3/4 owner/guest sync, 5 idle lobby, 6 racing (retire/finish logic), 7 front end ready.
void C_vt_003AA240::V02()
{
    g_netSession.Func_FCE80(0);
    switch (m_state) {
    case 0:
        m_state = 1;
        return;
    case 1:
        g_musicPlayer.SetModeOol(4);
        if (Func_2A060(false, true))
            m_state = 2;
        return;
    case 2:
        m_54 = g_audioTime;
        g_netSession.Func_FCE80(1);
        Func_2A160();
        HudInitModeWidgets(&g_hudManager);
        m_state = g_netSession.IsGameOwner() ? 3 : 4;
        return;
    case 3:
        if (Func_2A180(this))
            m_state = 5;
        return;
    case 4:
        if (Func_2A440(this))
            m_state = 5;
        return;
    case 5:
        Func_2A580();
        return;
    case 6: {
        g_musicPlayer.SetModeOol(5);
        UpdateCarParts();
        if (Func_2A5D0()) {
            CStateMachine &flow = g_playerFlows[0];
            flow.Notify(0x12, 0);
            *((char *)&g_raceState.racerPool[0] + 0x27D9) = 1;
            ReturnToFrontEndIfNeeded();
            m_state = 7;
        }
        bool anyFlagged = false;
        for (int i = 0; i < g_raceState.numRacers; i++) {
            if (*((char *)g_raceState.racers[i] + 0x1172))
                anyFlagged = true;
        }
        if (anyFlagged) {
            if (g_raceState.racerPool[0].progress.finished) {
                if (g_73B8A8 == 0)
                    g_raceState.racerPool[0].Retire(4);
            } else if (g_73B8A8 == 0) {
                if (SessionTask()->Slot16()) {
                    *(int *)((char *)&g_raceState.racerPool[0] + 0x111C) += 1500;
                    *(int *)((char *)&g_raceState.racerPool[0] + 0x1188) += 1500;
                }
                g_raceState.racerPool[0].Retire(5);
            }
        }
        bool allSettled = true;
        for (int i = 0; i < g_raceState.numRacers; i++) {
            CRacer *racer = g_raceState.racers[i];
            if (racer->progress.finished)
                continue;
            int kind = racer->progress.kind;
            bool notDisabled = true;
            if (kind == 2 && racer->progress.time > g_k3A7F34)
                notDisabled = !racer->progress.ai->disabled;
            bool atPlace = *(int *)((char *)racer + 0x16D8) == 2;
            if (notDisabled && !racer->progress.retired) {
                if (!(kind == 2 && racer->progress.ai->disabled) && !atPlace)
                    allSettled = false;
            }
        }
        if (allSettled) {
            if (g_raceState.racerPool[0].progress.finished) {
                if (g_73B8A8 == 0) {
                    bool noneAt4 = true;
                    for (int i = 0; i < g_raceState.numRacers; i++) {
                        CRacer *racer = g_raceState.racers[i];
                        if (!*((char *)racer + 0x1770) && *(int *)((char *)racer + 0x16D8) == 4)
                            noneAt4 = false;
                    }
                    if (!noneAt4) {
                        if (SessionTask()->Slot16()) {
                            *(int *)((char *)&g_raceState.racerPool[0] + 0x111C) += 1000;
                            *(int *)((char *)&g_raceState.racerPool[0] + 0x1180) += 1000;
                        }
                    }
                    g_raceState.racerPool[0].Retire(5);
                }
            } else if (g_73B8A8 == 0) {
                g_raceState.racerPool[0].Retire(4);
            }
        }
        if (!g_raceState.racerPool[0].progress.finished) {
            float raceTime = g_raceState.racerPool[0].progress.time;
            if (raceTime > 2.0f)
                *(float *)((char *)&g_raceState.racerPool[0] + 0x1354) =
                    g_raceState.racerPool[0].progress.startTimer - raceTime;
        }
        Func_2B2B0();
        return;
    }
    case 7:
        *(short *)&g_onlinePlayers[g_onlineActivePlayer].m_pad00[0x42] = 0;
        if (Func_2A720()) {
            g_block565064 = g_block73B8A0;
            m_state = 8;
        }
        return;
    }
}

// FUNCTION: 0x00028d70
// Slot 3 (shared by four modes): while the mode is in state 6 the first player's pad leaves it.
// CPad::Button18 (0x210E0) is inlined here, Button19Press is not.
void CModeCStated::V03()
{
    if (!g_feFade.m_19fe && m_state == 6) {
        CPad &pad = g_game.input.pads[g_game.input.padOfPlayer[0]];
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
bool C_vt_003AA240::V25(int kind, CCarEntity *a, CCarEntity *b, int d)
{
    bool ok = CModeCOnline::V25(kind, a, b, d);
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
void C_vt_003AA240::V29(CRacer *racer)
{
    char *r = (char *)racer;
    if (!racer->progress.retired) {
        racer->progress.retired = true;
        if (!g_game.IsShowingReplay()) {
            if (*(int *)(r + 0x1324) > 0x86) {
                if (g_game.current->mode->ScoreFlags())
                    *(int *)(r + 0x1328) = Max(0, *(int *)(r + 0x1328));
            } else {
                *(bool *)(r + 0x1205) = true;
                g_game.current->mode->ScoreFlags();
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

// FUNCTION: 0x00029080 ?V20@C_vt_003AA240@@UAEXPAUCCarEntity@@@Z
// Slot 20: the car's racer drops one boost level (unless it has finished).
void C_vt_003AA240::V20(CCarEntity *car)
{
    if (car->m_racer->progress.kind == 0) {
        int idx = car->m_racer->progress.playerIndex;
        m_timerB[idx] = 4.0f;
        m_timerC[idx] = 4.0f;
    }
    if (!car->m_racer->progress.finished) {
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
    }
    Func_197840(&car->m_racer->progress);
}

// FUNCTION: 0x00029140 ?ResetForRace@C_vt_003AA240@@UAEXXZ
// (i4v: MATCH, 18 -> 0: the scaled amount and the bar size read through a by-value copy (BarCopy) in BarTopUp, earned stored
// before fill is summed; the start-timer factor through g_game.current. Superseded history, was NONMATCHING: h10c: the two sums through five inlines with a local, 160 forms: 18 at best; f4b: 18 holds after 11 more Add-tail forms: `float e = bar.m_earned; float f = bar.m_fill;` then both stores, or `earned = amount; earned += bar.m_earned; amount += bar.m_fill;` 19 (everything as the game except earned = `movss xmm1,[earned]; addss xmm1,xmm0` for the game's `movaps xmm1,xmm0; addss xmm1,[earned]`); that form with earned through a racer offset, a `float *`, a second bar pointer or the full member path 23; sums field-first into locals 24; `fill = amount + m_fill` first 24; TU-local __forceinline tail / whole-Add helpers taking a bar pointer 28 / 32. esc671: 18 holds, Add tail only. The game: `movaps xmm1,xmm0` (earned = amount), `addss xmm0,[fill]` in place, `comiss`, `addss xmm1,[earned]`, earned stored before fill. Swapping the two stores of the kept form gives the game's store order at the same 18 (not kept: no gain). Through a `float *raw = (float *)&bar` the fill add is in place as in the game, but earned becomes `movss xmm1,[earned]; addss xmm1,xmm0` (19: `raw[15] += amount; raw[14] += amount`, also with `amount + raw[15]`, an inline by-value AddF helper, both sums amount-first, two locals); `float e = amount; e += raw[15]; raw[15] = e;` gives the game's copy + memory add but then the fill add loads the field (23; with the stores after both sums 24); a reference-returning RawAt template on bar or racer 28-32; member forms (real Add order 28, bar pointer 28, e/amount in place 19-24). esc306: 24 -> 18 with `fill = amount; earned = amount; fill += m_fill; earned += m_earned` (one load less: earned now adds the field to amount's own register; the game gives amount's register to fill and copies it for earned); declaration/add/store orders of the two, in-place `amount += m_fill`, and the clamp before the stores (29) all 18-29; esc114: 38 -> 24 with `bar.m_full = g_fe_463C65; if (bar.m_full)` (the test reads the stored flag back: forwarded, so DL is stored and copied to AL; this also gave the vcall's EAX); esc114 Add-tail forms all 24-40: Add's own `m_earned += a; m_fill += a` (28), an amount copy, earned/fill locals, in-place amount; the game keeps amount in XMM0 at the join after the vcall arm (ours reloads it from [esp+0x10]); left: the Add tail (game `movaps xmm1,xmm0` + `addss xmm0,[fill]`, ours loads fill/earned into xmm1/xmm2); tried: signed/unsigned switch, ranked local, mode local, fill-first, forceinline Add helper, real bar.Add call (not inlined, 299), amount+field operand order (neutral); kept: &g_fe_463C65 escaped in driver (54->42), bool full local (-> 42), fill temp computed before earned (-> 38); suspect: XMM reference-weight tie in the Add tail; best score 38)
// (h18c) 18 holds: the two sums in array elements or struct fields, 14 forms.
// (f38a) 18 holds. The flag store + Add expansion now come from BarSetFull / BarTopUp above (same code as the old in-line block). Everything up to the tail is identical; the tail differs in 6 rows: game `movaps xmm1,xmm0; addss xmm0,[fill]; comiss xmm0,[size]; addss xmm1,[earned]; store earned; store fill`, ours `movss xmm1,[fill]; addss xmm1,xmm0; comiss; addss xmm0,[earned]; store fill; store earned`. `float fill = scaled + bar.m_fill; float earned = scaled + bar.m_earned;` then earned, fill stored gives the game's row ORDER with both adds field-first (`movss xmm1,[fill]; movss xmm2,[earned]; addss xmm1,xmm0; ..`, 24) and flips both V20s' mulss; `earned = scaled; earned += m_earned; scaled += m_fill` 19; Add's own `+=` lines 28. The real CBoostBar::Add called from BarSetFull is not expanded at any -inlT (273; the driver already links score_001.cpp). The game's own Add 0x17A530 has the field-first rows, so the expansion here is not Add's body compiled in place.
// Slot 27: picks the start-timer length from the track id (a 64-bit CgsID switch), applies it to every
// network player's racer, keeps the boost bars topped up in ranked games, then the base reset.
void C_vt_003AA240::ResetForRace()
{
    float startTime;
    switch (*(CgsID *)&g_raceState.f0c) {
    case 0x67E5FE5A1F445000i64:
    case 0x67E5FE5A1F1D4000i64:
        startTime = 180.0f;
        break;
    case 0x67E5FE8044BD4000i64:
    case 0x67E5FE8044E45000i64:
        startTime = 300.0f;
        break;
    case 0x505305F59F1D4000i64:
    case 0x505305F59F445000i64:
    case 0x5053061BC4BD4000i64:
    case 0x5053061BC4E45000i64:
    case 0x50530641EA5D4000i64:
    case 0x50530641EA845000i64:
    case 0x67E5FEA66A5D4000i64:
    case 0x67E5FEA66A845000i64:
    case 0x67E5FECC8FFD4000i64:
    case 0x67E5FECC90245000i64:
    case 0xC4BD587D9F1D4000i64:
    case 0xC4BD587D9F445000i64:
    case 0xC4BD58A3C4BD4000i64:
    case 0xC4BD58A3C4E45000i64:
    case 0xC4BD58C9EA5D4000i64:
    case 0xC4BD58C9EA845000i64:
        startTime = 240.0f;
        break;
    case 0x67E63A1B0EBD4000i64:
    case 0x67E63A1B0EE45000i64:
    case 0x5053419069445000i64:
    case 0x50534190691D4000i64:
    case 0xC4BD941869445000i64:
    case 0xC4BD9418691D4000i64:
    case 0x67E639F4E91D4000i64:
    case 0x67E639F4E9445000i64:
    case 0x67E64BFCB1E45000i64:
    case 0x67E64BFCB1BD4000i64:
    case 0x67E64BD68C445000i64:
    case 0x67E64BD68C1D4000i64:
        startTime = 420.0f;
        break;
    case 0xC4BDA5FA0C1D4000i64:
    case 0xC4BDA5FA0C445000i64:
    case 0xC4BDA62031BD4000i64:
    case 0xC4BDA62031E45000i64:
        startTime = 360.0f;
        break;
    }
    startTime *= (float)((CSessionSlot6View *)g_game.current)->Slot06();    // g_session 0x4D5370, by the name BarTopUp uses
    for (int i = 0; i < g_netSession.m_numPlayers; i++) {
        CNetPlayer *player = g_netSession.m_players[i];
        CRacer *racer;
        CPlayerKey *key;
        if (!player) {
            racer = &g_raceState.racerPool[0];
            key = &g_localPlayerKey;
        } else {
            racer = (CRacer *)player->m_race;
            key = (CPlayerKey *)player->Name4B8();
        }
        if (key->m_32) {
            racer->progress.finished = true;
            racer->progress.numLaps = g_raceState.pointToPoint ? 1 : -1;
            BarSetFull(racer->progress.boostBar, g_fe_463C65);
        } else {
            racer->progress.finished = false;
            racer->progress.startTimer = startTime;
        }
    }
    CB3GameMode::ResetForRace();
}

// FUNCTION: 0x000296c0
// Slot 23 (racer a, racer b; ret 8): when the first local racer is hit by a finished racer, its boost
// drops by one, then the base handles the pair; a finished racer b gives an unfinished a 2000.
void C_vt_003AA240::V23(CRacer *a, CRacer *b)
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
        if (g_game.current->mode->ScoreFlags()) {
            RacerTotalA(b) += 2000;
            RacerTotalC(b) += 2000;
        }
    }
    CModeCOnline::V23(a, b);
}

// FUNCTION: 0x00029780
// Slot 31 (racer, event; ret 8, `this` unused): event 1 for a human racer who has not finished
// and a mode that scores awards adds a 3000 bonus to two of the racer's totals.
void C_vt_003AA240::V31(CRacer *racer, int event)
{
    if (racer->progress.kind == 0 && event == 1 && !racer->progress.finished) {
        if (g_game.current->mode->ScoreFlags()) {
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
        CB3GameMode::DrainBoost(racer, unused, reason);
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
