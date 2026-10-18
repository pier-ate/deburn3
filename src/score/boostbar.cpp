// The boost bar: tuning registration and the per-racer reset/update (config/tu_split.csv tu 475,
// 0x17A0F0-0x17A530; ../Export/ValueDB/Score.cfg). Add/TryStart follow in score_001/score_002.
#include "score/boostbar.h"
#include "core/valuedb.h"
#include "core/rdataconst.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "debug/entitymgr.h"           // g_frameTime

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
    RegisterFloats(&g_minBoostTime, "Minimum Boost Time (seconds)", "Boost Bar", "../Export/ValueDB/Score.cfg", 0.0f, 0.0f, 0);
    RegisterFloats(&g_minBoostRecoveryTime, "Minimum Boost Recovery Time (seconds)", "Boost Bar", "../Export/ValueDB/Score.cfg", 0.0f, 0.0f, 0);
    RegisterFloats(g_boostBarSizes, "Boost Bar sizes (Boost Units)", "Boost Bar", "../Export/ValueDB/Score.cfg", 0.0f, 720.0f, 4);
    RegisterFloats(g_boostEarningMult, "Boost Earning Multiplier", "Boost Bar", "../Export/ValueDB/Score.cfg", 0.0f, g_k3A7F34, 4);
    RegisterFloats(g_boostRate, "Boost Rate (Boost Units per Second)", "Boost Bar", "../Export/ValueDB/Score.cfg", 0.0f, 720.0f, 4);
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

// FUNCTION: 0x0017a3c0  (NONMATCHING: operand order of m_rate * g_minBoostTime (the game loads the global and multiplies by m_rate from memory); esc85: ours hoists the m_rate load above the m_multiplier/m_bonus stores, the game keeps it below them (same shape as audio_014 0x147700/0x147CE0); tried g_minBoostTime * m_rate, a forceinline SetMinFill(bar) helper (no change); sv48: m_minFill = g; m_minFill *= m_rate gives the game's load g / mulss [m_rate] order but reloads m_minFill (score 10); local temp, statement moves, volatile read, m_bonus/m_multiplier order no help; sv82: g*r and r*g both 11 (same code: VC canonicalises the operand order), float r/t temp copies, (&m_multiplier)[1] bonus store, const-this cast, double cast all no change; suspect: an inlined level-setter helper; best score 10)
// Caller 0x192EC8 (racer set-up). Level 0 tuning; always succeeds.
bool CBoostBar::Reset()
{
    m_2c = 0;
    m_30 = 0;
    m_size = g_boostBarSizes[0];
    m_rate = g_boostRate[0];
    m_multiplier = g_boostEarningMult[0];
    m_bonus = 0.0f;
    m_minFill = g_minBoostTime;
    m_minFill *= m_rate;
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

// FUNCTION: 0x0017a480  (NONMATCHING: block layout of the boost-end tests and XMM register choice; the logic matches; tried: !(a>=b) forms, 0<fill operand order, single goto-done exit (48, best); esc159: a second driver call site (the game has two, callsiteaudit at-risk) 48, plain if/else with `0.0f > m_fill` 48, a bool `end` flag 47, a ternary end condition 57 (game keeps `now` in XMM0, ours XMM1); suspect: game's clamp block sits mid-function with jb exits, now stays in xmm0; best score 48)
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
            if (now < m_startTime + g_minBoostTime)
                goto done;
            if (m_fill < 0.0f) {
            clamp:
                m_fill = 0.0f;
            }
        } else {
            if (0.0f < m_fill)
                goto done;
            goto clamp;
        }
        m_boosting = false;
        m_53 = false;
        m_endTime = now;
        UpdateEffects(racer);
        return;
    } else if (m_full || m_infinite) {
        m_fill = m_size;
    }
done:
    UpdateEffects(racer);
}
