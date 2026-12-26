// The boost bar: tuning registration and the per-racer reset/update (config/tu_split.csv tu 475,
// 0x17A0F0-0x17A530; ../Export/ValueDB/Score.cfg). Add/TryStart follow in score_001/score_002.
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
#include "core/consts/oldnames.h"
#include "score/boostbar.h"
#include "core/valuedb.h"
#include "core/rdataconst.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "debug/entitymgr.h"           // g_frameTime
#include "core/conv.h"                 // MATCH_VOLATILE
#include "race/playerflow.h"
#include "vehicle/carentity.h"
#include "core/maths.h"
#include "gamemodes/gamemode.h"

// The file's own constants, in the game's order (row 475 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krBoostBarStart = 0.0f;
extern const char kBoostBarCfg[64] = "../Export/ValueDB/Score.cfg"; // 0x003A2E48 (p5x: a constant array in the game, 64 bytes; score.cpp has its own)

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants475(float r) { return r * krBoostBarStart; }

float g_minBoostTime = 1.0f;                                        // 0x003F72DC
float g_minBoostRecoveryTime = 0.5f;                                // 0x003F72E0
float g_boostBarSizes[4] = { 240.0f, 360.0f, 600.0f, 720.0f };      // 0x003F72E4
float g_boostEarningMult[4] = { 1.0f, 1.5f, 2.5f, 3.0f };           // 0x003F72F4
float g_boostRate[4] = { 36.0f, 36.0f, 36.0f, 36.0f };            // 0x003F7304

// CValueRegistry::RegisterFloat (0x1AEE20) inlined: the game inlines it here (its out-of-line copy
// is called from the bigger registration functions). TODO(merge): RegisterFloat is probably a
// header inline in core/valuedb.h.
// esc230: __forceinline: the harness expands `inline` here, the whole-program link kept it out of line.
static __forceinline void RegisterFloats(float *var, const char *name, const char *group, const char *cfg,
                                  float min, float max, unsigned char count)
{
    CValueRegistry *r = &g_valueDB->m_registry;
    CValueEntry *e = r->Register(name, group, cfg, 0);
    e->type = VALUE_FLOAT;
    e->var = var;
    e->count = count;
    e->min = min;
    e->max = max;
    if (max != 0.0f || min != 0.0f)
        e->flags |= VALUEFLAG_RANGE;
    r->Apply(e);
    if (r->IsFileEnabled(cfg) == true) {
        r->Notify(e);
    } else {
        e->type = VALUE_FREE;
        r->m_count--;
    }
}


// FUNCTION: 0x0017a0f0
// Caller 0x16542 (start-up).
void RegisterBoostBarTuning()
{
    RegisterFloats(&g_minBoostTime, "Minimum Boost Time (seconds)", "Boost Bar", kBoostBarCfg, 0.0f, 0.0f, 0);
    RegisterFloats(&g_minBoostRecoveryTime, "Minimum Boost Recovery Time (seconds)", "Boost Bar", kBoostBarCfg, 0.0f, 0.0f, 0);
    RegisterFloats(g_boostBarSizes, "Boost Bar sizes (Boost Units)", "Boost Bar", kBoostBarCfg, 0.0f, 720.0f, 4);
    RegisterFloats(g_boostEarningMult, "Boost Earning Multiplier", "Boost Bar", kBoostBarCfg, 0.0f, g_k3A7F34, 4);
    RegisterFloats(g_boostRate, "Boost Rate (Boost Units per Second)", "Boost Bar", kBoostBarCfg, 0.0f, 720.0f, 4);
}

// FUNCTION: 0x0017a320
// Caller 0x1564B7 (shutdown).
void UnregisterBoostBarTuning()
{
    UnregisterValue(&g_minBoostTime);
    UnregisterValue(&g_minBoostRecoveryTime);
    UnregisterValue(g_boostBarSizes);
    UnregisterValue(g_boostEarningMult);
    UnregisterValue(g_boostRate);
}

// FUNCTION: 0x0017a3c0
// (esc276: the game loads g_minBoostTime into XMM1 and multiplies by m_rate from memory; only the
// MATCH_VOLATILE read of the global gives that operand order (RULES M5). Tried without it: g*r, r*g,
// `m_minFill = g; m_minFill *= m_rate` (10), temp locals, a forceinline SetBoostLevel(this, 0) helper
// (11), double cast, int copy of m_rate; storing m_rate before m_size flips the order too (2) but
// moves the stores.)
// Caller 0x192EC8 (racer set-up). Level 0 tuning; always succeeds.
bool CBoostBar::Reset()
{
    m_2c = 0;
    m_30 = 0;
    m_size = g_boostBarSizes[0];
    m_rate = g_boostRate[0];
    m_multiplier = g_boostEarningMult[0];
    m_bonus = 0.0f;
    m_minFill = *(MATCH_VOLATILE float *)&g_minBoostTime * m_rate;   // MATCH_VOLATILE: only form loading the global first (RULES M5)
    m_boosting = false;
    m_53 = false;
    m_full = false;
    m_infinite = false;
    m_54 = false;
    m_55 = false;
    m_56 = false;
    m_fill = 0.0f;
    m_earned = 0.0f;
    m_startTime = -1.0f;
    m_endTime = -1.0f;
    m_self = this;
    m_04 = 0.0f;
    m_08 = 0.0f;
    m_0c = 0.0f;
    m_10 = 0.0f;
    m_flame = 0.0f;
    m_20 = 0.0f;
    if (g_game.IsShowingReplay())
        m_30 = 2;
    return true;
}

// FUNCTION: 0x0017a480
// (esc245, ddc's form: the end-of-boost stores written out in both arms, `now >=` and `m_fill <= 0` tests.)
// Two callers (0x193698, 0x193E3D). Drains the bar while boosting and ends the boost when it runs
// dry (or, for a minimum-length boost, once the minimum time is over); then updates the effects.
void CBoostBar::Update(CRacer *racer)
{
    float now = racer->progress.time;
    if (m_boosting) {
        if (!m_full && !m_infinite)
            m_fill -= m_rate * g_frameTime;
        else
            m_fill = m_size;
        if (m_55)
            m_56 = true;
        if (m_53) {
            if (now >= m_startTime + g_minBoostTime) {
                if (m_fill < 0.0f)
                    m_fill = 0.0f;
                m_boosting = false;
                m_53 = false;
                m_endTime = now;
            }
        } else if (m_fill <= 0.0f) {
            m_fill = 0.0f;
            m_boosting = false;
            m_53 = false;
            m_endTime = now;
        }
    } else if (m_full || m_infinite) {
        m_fill = m_size;
    }
    UpdateEffects(racer);
}

// ---- score_001.cpp until q2x (tools/filemerge.py) ----
// FUNCTION: 0x0017a530
// Adds earned boost, scaled by the bar's multiplier and the game mode's earning scale. Not while a
// replay is showing. 13 callers (score handlers 0x1946D9.., game modes 0x29E7E, AI 0x171DEA).
void CBoostBar::Add(float amount)
{
    if (g_game.IsShowingReplay())
        return;
    amount = (m_bonus + m_multiplier) * amount;
    CB3GameMode *mode;
    if (g_game.current && (mode = g_game.current->mode) != 0)
        amount = mode->GetBoostEarnScale() * amount;
    m_earned += amount;
    m_fill += amount;
    if (m_fill > m_size)
        m_fill = m_size;
}

// ---- score_002.cpp until q2x (tools/filemerge.py) ----
// FUNCTION: 0x0017a5b0
// Starts a boost if the bar holds at least the minimum and the recovery time since the last boost
// has passed. Part of the boost already earned towards the next bar carries over. Callers: the
// player car update (0x117F90) and the AI car update (0x105340).
bool CBoostBar::TryStart(CCarEntity *car)
{
    float now = car->m_racer->progress.time;
    if (!m_boosting && m_fill >= m_minFill &&
        (m_endTime < 0.0f || now >= m_endTime + g_minBoostRecoveryTime)) {
        m_flame = 2.0f;
        m_boosting = true;
        m_53 = false;
        m_carried = MinF(m_pending * 0.4f, m_self->m_fill / g_boostBarSizes[3]);
        m_pending = 0.0f;
        // Through a base reference, so the call stays virtual (the game doesn't devirtualise it).
        if (car->m_control == 1)
            static_cast<CStateMachine &>(g_playerFlows[car->m_racer->progress.playerIndex]).Notify(0, 0);
        m_startTime = now;
        return true;
    }
    return false;
}
