// Engine DSP filter update (provisional; config/tu_split.csv tu 437, 0x159240-0x159330). Vehicle
// audio despite the "camera" label: one of the three per-entry handlers of the engine-sound
// update 0x149730 (entry kinds 0 = 0x159060, 1 = this, 2 = 0x159330).
#include "camera/enginedsp.h"

// FUNCTION: 0x00159240  (NONMATCHING: CDspFilter::ToFixed in audio/dspfilter.h converts from XMM0; written with core/ftoi.h's FloatToInt it matches, then differs only in register roles: the game keeps &g_engineDsp+player*0x74 in EBX as if SetGains clobbered EDX)
void UpdateEngineDsp(int player, const SDspSettings *settings)
{
    g_engineDsp.m_filters[player].m_filter.SetGains(settings->m_gainA, settings->m_gainB);
    g_engineDsp.m_filters[player].m_driveFixed = g_engineDsp.m_filters[player].m_filter.ToFixed(settings->m_drive * 0.125f);
    g_engineDsp.m_filters[player].m_mix = settings->m_mix;
    g_engineDsp.m_filters[player].m_mixFixed = g_engineDsp.m_filters[player].m_filter.ToFixed(settings->m_mix);
    for (unsigned id = 0; id < 13; id++)
        g_engineDsp.m_filters[player].m_filter.SetParam(id, settings->m_params[id]);
    g_engineDsp.m_filters[player].m_filter.Commit();
}
