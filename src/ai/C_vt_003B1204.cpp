// AI driver (vtable 0x3B1204, config/tu_split.csv tu 470, 0x1706A0-0x1717B0). Only the small
// functions are decompiled so far. Names are placeholders.
#include "ai/aidriver.h"
#include "game/racers.h"
#include "vehicle/vehiclemodel.h"
#include "vehicle/playercar.h"
#include "audio/vehicleaudiomgr.h"
#include "vehicle/netsnapshot.h"
#include "game/eventrequest.h"
#include "app/feloader.h"
#include "ai/aigaps.h"
#include "core/maths.h"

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

// The in-use flag at +0xC5 of an AI engine voice (as in vehiclemodel.cpp).
struct CAIVoiceFlag
{
    char pad00[0xC5];
    bool m_c5;
    char pad_c6[0x168 - 0xC6];
};

// FUNCTION: 0x00171100 ?Slot7@C_vt_003B1204@@UAE_NXZ (NONMATCHING: same voice-claim loop problem as 0x18C3D0: the original keeps three induction variables (index, flag pointer, 0x168 offset), shares one `xor eax,eax` for the session-skip and no-free-voice paths and builds the voice as set+i*0x168+0x550 after setting the flag; ours differs in loop layout; tried: i<5 index loop, explicit 3-IV do/while; permuter candidate)
// Claims an AI engine voice (as the shared C_vt_003B11C8::Slot7 does) and starts it; nothing to do
// until the race counters are set.
bool C_vt_003B1204::Slot7()
{
    C_vt_003B11C8 *car = (C_vt_003B11C8 *)this;
    if ((g_raceState.f0c | g_raceState.f10) == 0)
        return true;
    if (car->m_voice == 0) {
        CVehicleAudioAI *found = 0;
        if (g_session != (CSnapSession *)&g_tracker && g_session != (CSnapSession *)&g_feLoader) {
            int i = 0;
            unsigned off = 0;
            const bool *flag = &((CAIVoiceFlag *)&g_vehicleAudioMgr.m_set.m_ai[0])->m_c5;
            do {
                if (!*flag) {
                    CAIVoiceFlag *v = (CAIVoiceFlag *)&g_vehicleAudioMgr.m_set.m_ai[i];
                    v->m_c5 = true;
                    found = (CVehicleAudioAI *)v;
                    break;
                }
                off += 0x168;
                i++;
                flag += 0x168;
            } while (off < 0x708);
        }
        car->m_voice = found;
    }
    if (car->m_voice)
        return car->m_voice->Init(*(CgsID *)&car->m_1970, car->m_slot);
    return true;
}

// FUNCTION: 0x001716d0
// How far apart a and b are sideways: |(a - b) . right|, both flattened (a's right vector,
// used as-is when it has no horizontal length). a=EAX, b=ECX.
float CarGapOther(const CCarEntity *a, const CCarEntity *b)
{
    CVec4 diff = Vec4Sub(a->m_world.row[3], b->m_world.row[3]);
    CVec4 dir = a->m_world.row[0];
    dir.y = 0.0f;
    diff.y = 0.0f;
    CVec4 u;
    if (!(LengthSq(dir) < kVec4ZeroLenSq)) {
        dir.Normalise();
        u = dir;
    } else
        u = a->m_world.row[0];
    return Abs(diff.Dot(u));
}
