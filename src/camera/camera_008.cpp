// Engine DSP filter update (provisional; config/tu_split.csv tu 437, 0x159240-0x159330). Vehicle
// audio despite the "camera" label: one of the three per-entry handlers of the engine-sound
// update 0x149730 (entry kinds 0 = 0x159060, 1 = this, 2 = 0x159330).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/unitscale.h"
#include "camera/enginedsp.h"

// FUNCTION: 0x00159240  (MATCH m2c 8 -> 0: the byte offset in a local, the base formed in both arms of a ternary. Before: esc599: game stores m_driveFixed through the base (EBX) but m_mix/m_mixFixed through s (ESI); labs (build/agent_esc599/lab/c8_*.cpp) with a CEngineDsp member and with an explicit `CEngineDsp *dsp` first parameter, both called once with &g_engineDsp: 38, the address stays in ECX (LTCG does not propagate an address constant into the callee here); regalloc: game keeps &g_engineDsp+player*0x74 in EBX and s=EBX+0xB8 in ESI (player=EAX, settings=ECX), ours folds the global into displacements and uses EDX/EAX; tried: slot pointer local, swapped param order, float local for m_mix (49->20), all-through-s (46), CEngineDsp member with this=ECX (38: same EBX/ESI base shape but this not const-propagated), forceinline member wrapper (20, folds); esc296: SDspSettings member (this=settings) and (settings, player) order both keep player=EDX/settings=EAX (20); the CEngineDsp::UpdateFilter form gives the game's `lea base,[this+player*0x74]; lea esi,[base+0xB8]` reassociation, so the original is probably that member with `this` = &g_engineDsp constant-propagated by LTCG (which then leaves player=EAX, settings=ECX), but one constant driver call site, a stack `this` (dead asm) and the plain (int) conversion all failed to make LTCG propagate it (38); best score 20)
// f8b: f7a's lead landed (20 -> 8, conv SAME; SetGains is `extern inline` in src/audio/audio_019.cpp). The last 3
// rows (add eax,g + mov ebx,eax against the game's lea ebx,[eax+g]) stayed through 25 more forms
// (build/agent_f8b/c8): any named base (unsigned/int offset local, `player *= 0x74`, two-step pointer, reference,
// int + pointer operand order, unsigned arithmetic, gains read first, the base assigned inside the SetGains call, a
// __forceinline member taking the base as `this` or computing it from `this`) scores 8; every form without a named
// base folds g into the displacements (6: `mov ebx,eax`, [ebx+g+0xb8], [ebx+g+0xfc]; 24-40 when s comes from
// m_filters[player]). So VC never leaves `off + g` as a common subexpression by itself.
// f7a (20 -> 8 in scratch, build/agent_f7a/c8): two pieces.
// (1) CDspFilter::SetGains 0x152B50 as `extern inline __declspec(noinline)` (a COMDAT: callers treat it as
// clobber-all, esc514). With the exact clobber set LTCG keeps `settings` in EDX across the call (it arrives there);
// the game brings it in ECX and copies it to EDI. A fake `xor edx,edx` in SetGains gives the same code.
// (2) the base as a local: `char *base = (char *)&g_engineDsp + player * sizeof(SDspFilterSlot);
// SDspFilterSlot *s = (SDspFilterSlot *)(base + 0xB8);` with SetGains, m_mix, m_mixFixed, SetParam and Commit through
// s and `*(int *)(base + 0xFC)` for m_driveFixed: conv SAME (player=EAX, settings=ECX, either declaration order),
// EBX/ESI/EDI homes and the loop are the game's. (2) alone scores 37, (1) alone 35. Left at 8: the game forms the
// base with `lea ebx,[eax+g]` after the m_gainA load, ours `add eax,g` at the top + `mov ebx,eax` (the sum stays on
// the parameter's web); the same 8 for a CEngineDsp * base, typed pointer arithmetic, an int offset local, an (int)
// cast, m_gainA read first, no s local before SetGains. An inline `Dsp(player)` accessor (24-35) and an
// `extern CEngineDsp *const` defined in the driver (35) fold the address into the displacements again.
void UpdateEngineDsp(const SDspSettings *settings, int player)
{
    int off = player * sizeof(SDspFilterSlot);
    // matching: both arms are the same address; the test leaves no code, but the sum is then formed by `lea` where the
    // filter pointer needs it (m2c, 8 without)
    CEngineDsp *dsp = settings ? (CEngineDsp *)((char *)&g_engineDsp + off) : (CEngineDsp *)((char *)&g_engineDsp + off);
    SDspFilterSlot *s = &dsp->m_filters[0];
    s->m_filter.SetGains(settings->m_gainA, settings->m_gainB);
    dsp->m_filters[0].m_driveFixed = s->m_filter.ToFixed(settings->m_drive * 0.125f);
    float mix = settings->m_mix;
    s->m_mix = mix;
    s->m_mixFixed = s->m_filter.ToFixed(mix);
    for (unsigned id = 0; id < 13; id++)
        s->m_filter.SetParam(id, settings->m_params[id]);
    s->m_filter.Commit();
}
