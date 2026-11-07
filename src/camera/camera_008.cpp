// Engine DSP filter update (provisional; config/tu_split.csv tu 437, 0x159240-0x159330). Vehicle
// audio despite the "camera" label: one of the three per-entry handlers of the engine-sound
// update 0x149730 (entry kinds 0 = 0x159060, 1 = this, 2 = 0x159330).
#include "camera/enginedsp.h"

// FUNCTION: 0x00159240  (NONMATCHING esc599: game stores m_driveFixed through the base (EBX) but m_mix/m_mixFixed through s (ESI); labs (build/agent_esc599/lab/c8_*.cpp) with a CEngineDsp member and with an explicit `CEngineDsp *dsp` first parameter, both called once with &g_engineDsp: 38, the address stays in ECX (LTCG does not propagate an address constant into the callee here); regalloc: game keeps &g_engineDsp+player*0x74 in EBX and s=EBX+0xB8 in ESI (player=EAX, settings=ECX), ours folds the global into displacements and uses EDX/EAX; tried: slot pointer local, swapped param order, float local for m_mix (49->20), all-through-s (46), CEngineDsp member with this=ECX (38: same EBX/ESI base shape but this not const-propagated), forceinline member wrapper (20, folds); esc296: SDspSettings member (this=settings) and (settings, player) order both keep player=EDX/settings=EAX (20); the CEngineDsp::UpdateFilter form gives the game's `lea base,[this+player*0x74]; lea esi,[base+0xB8]` reassociation, so the original is probably that member with `this` = &g_engineDsp constant-propagated by LTCG (which then leaves player=EAX, settings=ECX), but one constant driver call site, a stack `this` (dead asm) and the plain (int) conversion all failed to make LTCG propagate it (38); best score 20)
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
