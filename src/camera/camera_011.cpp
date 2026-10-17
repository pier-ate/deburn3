// Engine-sound parameter rate limiting and a relocated data block (provisional;
// config/tu_split.csv tu 440, 0x1595A0-0x159750).
#include "audio/engineaudio.h"
#include "camera/relocdata.h"

// A plain C clamp (not core/maths.h's asm ClampF).
static inline float ClampValue(float v, float lo, float hi)
{
    if (v < lo)
        return lo;
    if (v > hi)
        return hi;
    return v;
}

// value = prev + clamp(value - prev, range). The reads happen in this order in the game (value,
// limits, then prev); reading prev first swaps XMM1/XMM2 in every block but the first.
static inline void LimitChange(float &value, const float &prev, const CParamRange &range)
{
    float v = value;
    float lo = range.min;
    float hi = range.max;
    float p = prev;
    value = ClampValue(v - p, lo, hi) + p;
}

// FUNCTION: 0x001595a0
// prev in EDX, cur in ECX, limits in EAX.
// esc227 (open): CVehicleSoundSlot::Set 0x14A0D0 recomputes `lea ebx,[esp+0x1C]` after the call instead
// of reusing ECX, i.e. the game assumes the full scratch clobber set (an out-of-line COMDAT, R6b); the
// final link knows this leaf keeps ECX (`mov ebx,ecx`). Fix: the body as a header inline in
// audio/engineaudio.h (an `inline` here is not emitted: no caller in this TU).
void LimitParamChange(const CEngineAudioParams *prev, CEngineAudioParams *cur,
                      const CParamRange *limits)
{
    LimitChange(cur->rpm, prev->rpm, limits[0]);
    // the gear (component 1) changes freely
    LimitChange(cur->throttle[0], prev->throttle[0], limits[2]);
    LimitChange(cur->throttle[1], prev->throttle[1], limits[3]);
    LimitChange(cur->throttle[2], prev->throttle[2], limits[4]);
    LimitChange(cur->speedMph, prev->speedMph, limits[5]);
}

// FUNCTION: 0x001596b0
void CRelocGroup::Relocate(char *base)
{
    items = (CRelocItem *)(base + (int)items);
    for (int i = 0; i < numItems; i++) {
        CRelocItem *item = &items[i];
        item->leaves = (CRelocLeaf *)(base + (int)item->leaves);
        for (int j = 0; j < item->numLeaves; j++) {
            CRelocLeaf &leaf = item->leaves[j];
            leaf.data += (int)base;
        }
    }
}

// FUNCTION: 0x00159710
void CRelocSet::Relocate(char *base)
{
    groups = (CRelocGroup *)(base + (int)groups);
    for (int i = 0; i < numGroups; i++)
        groups[i].Relocate(base);
    extra += (int)base;
}
