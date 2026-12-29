// Transforms 2D points by a 2D matrix.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/screen.h"
#include "render/matrix2d.h"

// The file's own constant.
const float krMatrixQuarter = 0.25f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants95(float r) { return r * krMatrixQuarter; }

// FUNCTION: 0x00048090
// dst[i] = src[i] * m, with the translation. Must stay: the products as named locals, `sum.x + partX.x` but `partY.x + sum.x`, the order
// of the parameters, and `extern inline`: the callers then assume that it changes every XMM register, as in the game.
extern inline __declspec(noinline) void TransformPoints(CVec2 *dst, const CVec2 *src, const CMatrix2D &m, int count)
{
    for (int i = 0; i < count; i++) {
        const CVec2 &point = src[i];
        CVec2 sum = m.t;
        CVec2 partX = m.x * point.x;
        sum.x = sum.x + partX.x;
        sum.y = sum.y + partX.y;
        CVec2 partY = m.y * point.y;
        sum.x = partY.x + sum.x;
        sum.y = partY.y + sum.y;
        dst[i] = sum;
    }
}
