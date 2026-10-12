// Engine-sound config relocation and engine-sound parameters (provisional; config/tu_split.csv tu 439,
// 0x159470-0x1595A0). The CSV calls this camera; 0x1594E0 is really vehicle-audio support.
#include "audio/engineaudio.h"
#include "core/rdataconst.h"            // g_k38994C
#include "vehicle/carentity.h"

// FUNCTION: 0x00159470
// this in EDI. Turns the self-relative offsets of the loaded block into pointers.
void CEngineSoundCfg::Relocate()
{
    if (groups) {
        groups = (CCurveGroup *)((char *)this + (int)groups);
        for (int i = 0; i < numGroups; i++) {
            CCurveGroup *g = &groups[i];
            if (g->curves) {
                g->curves = (CSoundCurve *)((char *)g + (int)g->curves);
                for (int j = 0; j < g->numCurves; j++) {
                    CSoundCurve *c = &g->curves[j];
                    if (c->points)
                        c->points = (CCurvePoint *)((char *)c + (int)c->points);
                }
            }
        }
    }
}

// FUNCTION: 0x001594e0
// this in EAX, out in EDX, f18 on the stack (ret 4).
void __stdcall GetEngineParamsOf(CEngineAudioParams *out, const CEngineAudioSource &src, float f18)
{
    CCarEntity *car = g_playerSlots[src.m_player].car;
    out->rpm = ((float)src.m_player * 0.02f + 1.0f) * (car->m_engineSpeed * 9.549296f);
    out->gear = (float)car->m_gear;

    float throttle;
    if (car->m_engineOff == 0) {
        throttle = car->m_throttle;
        if (car->m_boosting) {
            if (throttle < g_k3A5600)
                throttle = g_k3A5600;
            else if (throttle > 1.0f)
                throttle = 1.0f;
        }
    } else {
        throttle = 0.0f;
    }
    out->throttle[0] = throttle;
    out->throttle[1] = throttle;
    out->throttle[2] = throttle;
    out->speedMph = car->m_speed * g_k38994C;
    out->f18 = f18;
}
