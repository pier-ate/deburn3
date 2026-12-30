// The impulse between two bodies at a contact (0x10F8D0).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/constvector.h"
#define kYAxis kUpAxis                                                  // a name of its own: setstate.cpp's kYAxis is a public name too
extern const CConstVector kYAxis;                                       // 0x0040A8C0 g_vecUp: see the end of the file
#define kZeroVector kBodyZeroVector
extern const CConstVector kZeroVector;                                  // 0x004A3830 g_carVecZero: the same
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"

// The file's own constant; four other vehicle files have it too. The function only keeps it.
const float krBodyGravity = -20.0f;                                     // no reader found
inline float UnplacedConstants370(float r) { return r * krBodyGravity; }
#include <math.h>
#include "core/conv.h"
#include "core/vec4.h"
#include <string.h>
#include "core/defs.h"
#include "core/vec2.h"
#include "traffic/carview.h"
#include "game/b3game.h"                // not used here, but must stay: without it 0x112E70 (entitytable.cpp) changes
#include "physics/impactbody.h"

// I^-1 (r x n) for one body.
static __forceinline CVec4 ImpactSpin(const CImpactBody *b, const CVec4 &r, const CVec4 &n)
{
    CVec4 rxn = Vec4Cross(r, n);
    float x = rxn.x, y = rxn.y, z = rxn.z;
    __m128 pz = _mm_mul_ps(b->m_invInertia.row[2].v, _mm_load1_ps(&z));
    __m128 py = _mm_mul_ps(b->m_invInertia.row[1].v, _mm_load1_ps(&y));
    __m128 px = _mm_mul_ps(b->m_invInertia.row[0].v, _mm_load1_ps(&x));
    CVec4 w;
    w.v = _mm_add_ps(_mm_add_ps(px, py), pz);
    return w;
}

// (I^-1 (r x n)) x r for one body.
static __forceinline CVec4 ImpactAngular(const CImpactBody *b, const CVec4 &r, const CVec4 &n)
{
    CVec4 w = ImpactSpin(b, r, n);
    return Vec4Cross(w, r);
}

// FUNCTION: 0x0010f8d0 ContactImpulse2
// Two-body version of 0x106720 (0x1220F0 is its other one-body form): the impulse along n between bodies a and b at the
// contact points pa/pb for the closing velocity vel, with restitution e. Writes n * -|j| to out and returns j.
// ca must be worked out in these steps, after cb, and the denominator in three statements.
float __stdcall ContactImpulse2(CImpactBody *a, CImpactBody *b, const CVec4 *pa, const CVec4 *pb, const CVec4 *vel, const CVec4 *n, float e, CVec4 *out)
{
    CONV_STACK(n);
    float vn = n->Dot(*vel);
    CVec4 ra = Vec4Sub(*pa, a->m_matrix->row[3]);
    CVec4 rb = Vec4Sub(*pb, b->m_matrix->row[3]);
    CVec4 ca, cb;
    CVec4 wa = ImpactSpin(a, ra, *n);
    __m128 wa1 = _mm_shuffle_ps(wa.v, wa.v, 0xC9);
    __m128 wa2 = _mm_shuffle_ps(wa1, wa1, 0xC9);
    __m128 ra1 = _mm_shuffle_ps(ra.v, ra.v, 0xD2);
    __m128 ra2 = _mm_shuffle_ps(ra1, ra1, 0xD2);
    cb = ImpactAngular(b, rb, *n);
    ca.v = _mm_sub_ps(_mm_mul_ps(wa1, ra1), _mm_mul_ps(wa2, ra2));
    CVec4 sum = Vec4Add(ca, cb);
    float num = (e + 1.0f) * vn;
    float denom = 1.0f / b->m_mass;
    denom += 1.0f / a->m_mass;
    denom += sum.Dot(*n);
    float j = (0.0f - num) / denom;
    float mag = 0.0f - fabsf(j);
    out->v = _mm_mul_ps(n->v, _mm_load1_ps(&mag));
    return j;
}

// g_vecUp, which the AI, effects and traffic files read, is this file's copy of kYAxis (worldaxes.h; the three vectors
// are at 0x40A8B0-0x40A8DF), and g_carVecZero its copy of kZeroVector.
#pragma comment(linker, "/alternatename:?g_vecUp@@3UCVec4F@@A=?kUpAxis@@3UCConstVector@@B")
#pragma comment(linker, "/alternatename:?g_carVecZero@@3UCVec4F@@A=?kBodyZeroVector@@3UCConstVector@@B")
