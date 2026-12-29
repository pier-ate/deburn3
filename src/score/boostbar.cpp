// The boost bar of a racer: tuning values, reset, per-frame drain, adding boost and starting to boost.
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
#include "score/boostbar.h"
#include "core/valuedb.h"
#include "core/rdataconst.h"
#include "game/b3game.h"
#include "game/racers.h"
#include "world/entitymgr.h"           // g_frameTime
#include "core/conv.h"                 // MATCH_VOLATILE
#include "race/playerflow.h"
#include "vehicle/carentity.h"
#include "core/maths.h"
#include "gamemodes/gamemode.h"

// The file's own constants, in the game's order.
const float krBoostBarStart = 0.0f;
extern const char kBoostBarCfg[64] = "../Export/ValueDB/Score.cfg"; // 0x003A2E48 (score.cpp has its own)

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants475(float r) { return r * krBoostBarStart; }

float g_minBoostTime = 1.0f;                                        // 0x003F72DC
float g_minBoostRecoveryTime = 0.5f;                                // 0x003F72E0
float g_boostBarSizes[4] = { 240.0f, 360.0f, 600.0f, 720.0f };      // 0x003F72E4
float g_boostEarningMult[4] = { 1.0f, 1.5f, 2.5f, 3.0f };           // 0x003F72F4
float g_boostRate[4] = { 36.0f, 36.0f, 36.0f, 36.0f };            // 0x003F7304

// The body of CValueRegistry::RegisterFloat (0x1AEE20), which the game has inlined here. Must stay __forceinline.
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
    RegisterFloats(g_boostEarningMult, "Boost Earning Multiplier", "Boost Bar", kBoostBarCfg, 0.0f, kTen, 4);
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
// An empty bar of level 0, for the racer's set-up; in crash events the level is then 2, but the size and the other values stay those
// of level 0. Always succeeds.
bool CBoostBar::Reset()
{
    m_2c = 0;
    m_level = 0;
    m_size = g_boostBarSizes[0];
    m_rate = g_boostRate[0];
    m_multiplier = g_boostEarningMult[0];
    m_bonus = 0.0f;
    m_minFill = *(MATCH_VOLATILE float *)&g_minBoostTime * m_rate;   // MATCH_VOLATILE: ONLY-MATCHING, the global must be read first
    m_boosting = false;
    m_boostRelease = false;
    m_full = false;
    m_infinite = false;
    m_54 = false;
    m_locked = false;
    m_usedWhileLocked = false;
    m_fill = 0.0f;
    m_earned = 0.0f;
    m_startTime = -1.0f;
    m_endTime = -1.0f;
    m_self = this;
    m_speedBlur = 0.0f;
    m_blurStrength = 0.0f;
    m_lateRamp = 0.0f;
    m_boostRamp = 0.0f;
    m_flame = 0.0f;
    m_onsetPulse = 0.0f;
    if (g_game.IsCrashMode())
        m_level = 2;
    return true;
}

// FUNCTION: 0x0017a480
// Drains the bar while boosting and ends the boost when it runs dry or, if it was let go (m_boostRelease), once the minimum
// time is over; then updates the effects. The stores that end the boost must stay written out in both arms.
void CBoostBar::Update(CRacer *racer)
{
    float now = racer->progress.time;
    if (m_boosting) {
        if (!m_full && !m_infinite)
            m_fill -= m_rate * g_frameTime;
        else
            m_fill = m_size;
        if (m_locked)
            m_usedWhileLocked = true;
        if (m_boostRelease) {
            if (now >= m_startTime + g_minBoostTime) {
                if (m_fill < 0.0f)
                    m_fill = 0.0f;
                m_boosting = false;
                m_boostRelease = false;
                m_endTime = now;
            }
        } else if (m_fill <= 0.0f) {
            m_fill = 0.0f;
            m_boosting = false;
            m_boostRelease = false;
            m_endTime = now;
        }
    } else if (m_full || m_infinite) {
        m_fill = m_size;
    }
    UpdateEffects(racer);
}

// FUNCTION: 0x0017a530
// Adds earned boost, scaled by the bar's multiplier and the game mode's earning scale. Not in
// crash events. The score's handlers, the game modes and the AI call it.
void CBoostBar::Add(float amount)
{
    if (g_game.IsCrashMode())
        return;
    amount = (m_bonus + m_multiplier) * amount;
    CB3StageLogic *mode;
    if (g_game.current && (mode = g_game.current->mode) != 0)
        amount = mode->GetBoostEarnScale() * amount;
    m_earned += amount;
    m_fill += amount;
    if (m_fill > m_size)
        m_fill = m_size;
}

// FUNCTION: 0x0017a5b0
// Starts a boost if the bar holds at least the minimum and the recovery time since the last boost
// has passed. The longer the car went without boost and the fuller the bar, the stronger the effects (m_carried). Callers: the
// player car update (0x117F90) and the AI car update (0x105340).
bool CBoostBar::TryStart(CCarEntity *car)
{
    float now = car->m_racer->progress.time;
    if (!m_boosting && m_fill >= m_minFill &&
        (m_endTime < 0.0f || now >= m_endTime + g_minBoostRecoveryTime)) {
        m_flame = 2.0f;
        m_boosting = true;
        m_boostRelease = false;
        m_carried = MinF(m_pending * 0.4f, m_self->m_fill / g_boostBarSizes[3]);
        m_pending = 0.0f;
        // Through a base reference, so the call stays virtual (the game doesn't devirtualise it).
        if (car->m_driverKind == DRIVERKIND_LOCAL)
            static_cast<CStateMachine &>(g_playerFlows[car->m_racer->progress.playerIndex]).Notify(CAMEVENT_BOOST, 0);
        m_startTime = now;
        return true;
    }
    return false;
}
