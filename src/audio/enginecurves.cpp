// The curves of the engine sound (nothing to do with cameras): each gives one output, such as a volume, from one input.
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "camera/trackdata.h"
#include "audio/enginesoundcfg.h"

// The file's own constants, in the game's order: how many sections the camera's curve of each race track has. The PS2
// prototype has 18 single constants; here they must be at least two objects, because of where they begin in memory (one
// array would stand on a multiple of 8). Lakeside, then Downtown, Waterfront, the American motorway 1, American
// point-to-point 1 and 2, Alpine, Vineyard, Winter City, Riviera, the European motorways 2 and 1, European point-to-point
// 1 and 2, Golden City, Dockside, Island Paradise and the Asian motorway 1.
extern const int g_numSectionsLakeside = 39;             // 0x003A0B5C
extern const int g_numSectionsRaceSplines[17] = { 26, 33, 92, 54, 56, 44, 29, 32, 29, 64, 80, 75, 49, 32, 45, 35, 96 }; // 0x003A0B60: no reader found
void EvaluateCurve(const CSoundCurve *curve, const float *inputs, float *out);

// FUNCTION: 0x00158e30
// Each group's outputs start at 1. The chained assignments must stay.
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
// Piecewise-linear lookup of inputs[input] in the curve's points (clamped to the curve's range); output slot 0, the volume, is
// multiplied, so that several curves can turn it down, the others are assigned. At or past the last point the loop runs out with
// i on that point and the point behind the curve is read too; it does no harm, as x lies exactly on point i.
void EvaluateCurve(const CSoundCurve *curve, const float *inputs, float *out)   // must not be static: the link orders the functions by name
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
