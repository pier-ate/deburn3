// The sound filter of a car's engine (nothing to do with cameras): one of the three handlers of the engine-sound
// update 0x149730 (entry kinds 0 = 0x159060, 1 = this, 2 = 0x159330).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include "camera/enginedsp.h"

// FUNCTION: 0x00159240
// Sends the settings of an entry to a filter; `filter` counts the filter entries of the one car that has the filters, not the
// players. The filters lie 0x74 bytes apart from g_engineDsp+0xB8. The settings are the 20 outputs of the layer's curves, so the
// parameter 12 is read from the next layer's outputs; it does no harm, as SetParam uses only the parameters 0 to 2.
void UpdateEngineDsp(const SDspSettings *settings, int filter)
{
    int off = filter * sizeof(SDspFilterSlot);
    // ONLY-MATCHING: equal arms, so that the address is worked out late (the test leaves no code)
    CEngineDsp *dsp = settings ? (CEngineDsp *)((char *)&g_engineDsp + off) : (CEngineDsp *)((char *)&g_engineDsp + off);
    SDspFilterSlot *s = &dsp->m_filters[0];
    s->m_filter.SetGains(settings->m_gainA, settings->m_gainB);
    dsp->m_filters[0].m_filter.m_driveFixed = s->m_filter.ToFixed(settings->m_drive * 0.125f);
    float mix = settings->m_mix;
    s->m_filter.m_mix = mix;
    s->m_filter.m_mixFixed = s->m_filter.ToFixed(mix);
    for (unsigned id = 0; id < 13; id++)
        s->m_filter.SetParam(id, settings->m_params[id]);
    s->m_filter.Commit();
}
