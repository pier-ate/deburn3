// Track data relocation and engine-sound curve evaluation (provisional; config/tu_split.csv
// tu 435, 0x158DE0-0x159060).
#include "camera/trackdata.h"
#include "audio/enginesoundcfg.h"

// FUNCTION: 0x00158de0
// this in ECX. Every offset is relative to the structure that holds it.
void CTrackData::Relocate()
{
    entries = (CTrackEntry *)((char *)this + (int)entries);
    table18 += (int)this;
    table1C += (int)this;
    table20 += (int)this;
    for (int i = 0; i < numEntries; i++) {
        CTrackEntry *e = &entries[i];
        e->a = (char *)e + (int)e->a;
        e->b += (int)e;
        e->c += (int)e;
    }
}

// A plain C clamp (not core/maths.h's asm ClampF).
static inline float ClampValue(float v, float lo, float hi)
{
    if (v < lo)
        return lo;
    if (v > hi)
        return hi;
    return v;
}

// FUNCTION: 0x00158f40
// The game keeps the points in ESI and n-1 in EDX; every variant tried (declaration order, a
// `last` local, while/goto searches, a member function, a point reference) gets EDX/ESI. The
// clamp, the 4x-unrolled search (VC 7.1 unrolls it by itself) and the interpolation otherwise agree.
// curve in EDI, inputs in ECX, out in EBX. Piecewise-linear lookup of inputs[input] in the
// curve's points (clamped to the curve's range); output slot 0 is multiplied, others assigned.
void EvaluateCurve(const CSoundCurve *curve, const float *inputs, float *out)   // not static: the final link's /ORDER needs the name, LNK4037
{
    float v = inputs[curve->input];
    int i;
    float x = ClampValue(v, curve->points[0].x, curve->points[curve->numPoints - 1].x);
    for (i = 0; i < curve->numPoints - 1; i++) {
        if (x >= curve->points[i].x)
            if (x < curve->points[i + 1].x) {
                break;
            }
    }
    float dx = curve->points[i + 1].x - curve->points[i].x;
    float y;
    if (dx != 0.0f) {
        float y0 = curve->points[i].y;
        y = (x - curve->points[i].x) / dx * (curve->points[i + 1].y - y0) + y0;
    } else {
        y = curve->points[i].y;
    }
    if (curve->output == 0)
        out[curve->output] *= y;
    else
        out[curve->output] = y;
}

// FUNCTION: 0x00158e30
// Each group's outputs start at 1 (the chained assignments keep 1.0f in XMM3 for the stores;
// separate statements store it as an integer immediate).
void CEngineSoundEval::EvaluateCurves(const CEngineSoundCfg *cfg, const float *inputs,
                                      float (*out)[CURVE_OUTPUTS])
{
    float *o = out[0];
    for (unsigned i = 0; i < cfg->numGroups; i++, o += CURVE_OUTPUTS) {
        o[9] = o[8] = o[7] = o[6] = o[5] = o[4] = o[3] = o[2] = o[1] = o[0] = 1.0f;
        o[19] = o[18] = o[17] = o[16] = o[15] = o[14] = o[13] = o[12] = o[11] = o[10] = 1.0f;
        const CCurveGroup *g = &cfg->groups[i];
        for (unsigned j = 0; j < g->numCurves; j++)
            EvaluateCurve(&g->curves[j], inputs, o);
    }
}
