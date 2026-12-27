// Track data relocation and engine-sound curve evaluation (provisional; config/tu_split.csv
// tu 435, 0x158DE0-0x159060).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "camera/trackdata.h"
#include "audio/enginesoundcfg.h"

// The file's own constants, in the game's order (row 426 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
// (q37x) At least two objects: the numbers begin at 4 mod 8, and an array of 64 bytes or more stands on 8 bytes. Where they are divided is not known.
extern const int g_trackNumber3A0B5C = 39;               // 0x003A0B5C
extern const int g_trackNumbers3A0B60[17] = { 26, 33, 92, 54, 56, 44, 29, 32, 29, 64, 80, 75, 49, 32, 45, 35, 96 }; // 0x003A0B5C: no reader found
void EvaluateCurve(const CSoundCurve *curve, const float *inputs, float *out);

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
