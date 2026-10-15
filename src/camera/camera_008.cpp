// Engine DSP filter update (provisional; config/tu_split.csv tu 437, 0x159240-0x159330). Vehicle
// audio despite the "camera" label: one of the three per-entry handlers of the engine-sound
// update 0x149730 (entry kinds 0 = 0x159060, 1 = this, 2 = 0x159330).
#include "camera/enginedsp.h"

// FUNCTION: 0x00159240  (NONMATCHING regalloc: game keeps &g_engineDsp+player*0x74 in EBX (player=EAX, settings=ECX), ours uses EDX/EAX; tried: slot pointer local, swapped param order (no change), float local for m_mix (49->20); suspect: callee clobber set of SetGains/entry regs; best score 20)
void UpdateEngineDsp(int player, const SDspSettings *settings)
{
    SDspFilterSlot *s = &g_engineDsp.m_filters[player];
    s->m_filter.SetGains(settings->m_gainA, settings->m_gainB);
    g_engineDsp.m_filters[player].m_driveFixed = g_engineDsp.m_filters[player].m_filter.ToFixed(settings->m_drive * 0.125f);
    float mix = settings->m_mix;
    g_engineDsp.m_filters[player].m_mix = mix;
    g_engineDsp.m_filters[player].m_mixFixed = g_engineDsp.m_filters[player].m_filter.ToFixed(mix);
    for (unsigned id = 0; id < 13; id++)
        g_engineDsp.m_filters[player].m_filter.SetParam(id, settings->m_params[id]);
    g_engineDsp.m_filters[player].m_filter.Commit();
}
