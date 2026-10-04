// AI driver (vtable 0x3B1204, config/tu_split.csv tu 470, 0x1706A0-0x1717B0). Only the small
// functions are decompiled so far. Names are placeholders.
#include "ai/aidriver.h"
#include "game/racers.h"
#include "vehicle/vehiclemodel.h"
#include "vehicle/playercar.h"

// TODO(merge): CRaceState +0x16 (0x0073A19A) is inside pad15 in game/racers.h.
static inline bool RaceState16() { return *((bool *)&g_raceState + 0x16); }

// FUNCTION: 0x00170990
void C_vt_003B1204::Slot2()
{
    m_2410 = 0xFF;
    Func_18DD20();
    m_2464 = 0x18;
}

// FUNCTION: 0x001709b0
void C_vt_003B1204::Slot4()
{
    Func_1709F0(this, RaceState16());
    m_18fa = false;
    m_18fb = true;
    m_19c0.v = _mm_setzero_ps();
    m_19d0.v = _mm_setzero_ps();
    m_planner.Reset();
}

// FUNCTION: 0x001714c0
// Caller 0x1708E4 (Slot1) calls this before 0x1711B0.
void C_vt_003B1204::Update1714C0()
{
    if (!m_18fa && m_1920 == 1 && m_19a8) {
        m_19a8 = false;
        Slot8(0);
    }
}

// FUNCTION: 0x00171650
// Slot 8: restart the (shared) vehicle model; on a restart the AI also clears its steering state,
// otherwise the car's matrix is reset (+0x10) and the car's master matrix is re-applied.
void C_vt_003B1204::Slot8(bool restart)
{
    ((C_vt_003B11C8 *)this)->C_vt_003B11C8::Slot8(restart);
    if (restart) {
        m_19c0.v = _mm_setzero_ps();
        m_19d0.v = _mm_setzero_ps();
        m_planner.Reset();
        Func_1709F0(this, RaceState16());
        *((bool *)this + 0x245E) = true;
        return;
    }
    SMat4 *m = (SMat4 *)((char *)this + 0x10);
    m->r[3].y = -100000.0f;
    SetMasterMatrix(m, *(SMatHolder **)((char *)this + 0x2440));
}
