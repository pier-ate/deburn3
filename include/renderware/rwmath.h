/*
 * RenderWare Graphics 3.6 (RW36Active) for Xbox: the inline mathematics of the core. Square roots are SSE instructions here;
 * the arc cosine is FreeBSD's __ieee754_acosf (fdlibm).
 */
#ifndef RENDERWARE_RWMATH_H
#define RENDERWARE_RWMATH_H

#include <xmmintrin.h>

#include "rwplcore.h"

typedef union RwSplitBits {
    RwReal   nReal;
    RwInt32  nInt;
    RwUInt32 nUInt;
} RwSplitBits;

static __inline void rwSqrt(RwReal *root, RwReal in)
{
    _mm_store_ss(root, _mm_sqrt_ss(_mm_set_ss(in)));
}

/* the processor's approximation of 1 / sqrt(in), good to 12 bits; 0 for 0 and for negative numbers */
static __inline void rwInvSqrt(RwReal *recip, RwReal in)
{
    __m128 x = _mm_set_ss(in);
    __m128 positive = _mm_cmpgt_ss(x, _mm_setzero_ps());

    _mm_store_ss(recip, _mm_and_ps(_mm_rsqrt_ss(x), positive));
}

/*
 * Towards zero. The game's code always has the value in memory and the result in EAX, with a copy of EAX behind it: that is an inline
 * assembly function without a return statement. The intrinsic _mm_cvttss_si32 gives other registers.
 */
#pragma warning(push)
#pragma warning(disable : 4035)
static __forceinline RwInt32 rwInt32FromReal(RwReal x)
{
    __asm cvttss2si eax, x
}
#pragma warning(pop)

/* both at once */
static __inline void rwSqrtInvSqrt(RwReal *root, RwReal *recip, RwReal in)
{
    __m128 x = _mm_set_ss(in);
    __m128 r = _mm_sqrt_ss(x);
    __m128 positive, q;

    _mm_store_ss(root, r);
    positive = _mm_cmpgt_ss(r, _mm_setzero_ps());
    q = _mm_rsqrt_ss(x);
    q = _mm_and_ps(q, positive);
    _mm_store_ss(recip, q);
}

#define RwV3dNormalizeMacro(o, a)                                      \
    do {                                                                \
        RwReal _recip;                                                  \
                                                                        \
        rwInvSqrt(&_recip, RwV3dDotProductMacro(a, a));                 \
        RwV3dScaleMacro(o, a, _recip);                                  \
    } while (0)

/* p(z) / q(z), the rational approximation of (asin(x) - x) / x with z = x^2 */
#define rwAcosP(z)                                                                                                          \
    ((z) * (1.6666667163e-01f + (z) * (-3.2556581497e-01f + (z) * (2.0121252537e-01f + (z) * (-4.0055535734e-02f +          \
     (z) * (7.9153501429e-04f + (z) * 3.4793309169e-05f))))))
#define rwAcosQ(z)                                                                                                          \
    (1.0f + (z) * (-2.4033949375e+00f + (z) * (2.0209457874e+00f + (z) * (-6.8828397989e-01f + (z) * 7.7038154006e-02f))))

#define RwACosMacro(result, x)                                                                                              \
    do {                                                                                                                    \
        RwSplitBits _u;                                                                                                     \
        RwReal _x = (x);                                                                                                    \
        RwInt32 _hx, _ix;                                                                                                   \
                                                                                                                            \
        _u.nReal = _x;                                                                                                      \
        _hx = _u.nInt;                                                                                                      \
        _ix = _hx & 0x7fffffff;                                                                                             \
        if (_ix >= 0x3f800000) {                        /* |x| >= 1 */                                                      \
            if (_hx > 0) {                                                                                                  \
                *(result) = 0.0f;                                                                                           \
            } else {                                                                                                        \
                *(result) = 3.1415927410e+00f;                                                                              \
            }                                                                                                               \
        } else if (_ix < 0x3f000000) {                  /* |x| < 0.5 */                                                     \
            if (_ix <= 0x23000000) {                                                                                        \
                *(result) = 1.5707963705e+00f;                                                                              \
            } else {                                                                                                        \
                RwReal _z = _x * _x;                                                                                        \
                RwReal _p = rwAcosP(_z);                                                                                    \
                RwReal _q = rwAcosQ(_z);                                                                                    \
                RwReal _r = _p / _q;                                                                                        \
                                                                                                                            \
                *(result) = 1.5707962513e+00f - (_x - (7.5497894159e-08f - _x * _r));                                       \
            }                                                                                                               \
        } else if (_hx < 0) {                           /* x <= -0.5 */                                                     \
            RwReal _z = (1.0f + _x) * 0.5f;                                                                                 \
            RwReal _p = rwAcosP(_z);                                                                                        \
            RwReal _q = rwAcosQ(_z);                                                                                        \
            RwReal _s, _r, _w;                                                                                              \
                                                                                                                            \
            rwSqrt(&_s, _z);                                                                                                \
            _r = _p / _q;                                                                                                   \
            _w = _r * _s - 7.5497894159e-08f;                                                                               \
            *(result) = 3.1415925026e+00f - 2.0f * (_s + _w);                                                               \
        } else {                                        /* x >= 0.5 */                                                      \
            RwReal _z = (1.0f - _x) * 0.5f;                                                                                 \
            RwReal _s, _df, _c, _p, _q, _r, _w;                                                                             \
                                                                                                                            \
            rwSqrt(&_s, _z);                                                                                                \
            _u.nReal = _s;                                                                                                  \
            _u.nInt &= 0xfffff000;                                                                                          \
            _df = _u.nReal;                                                                                                 \
            _c = (_z - _df * _df) / (_s + _df);                                                                             \
            _p = rwAcosP(_z);                                                                                               \
            _q = rwAcosQ(_z);                                                                                               \
            _r = _p / _q;                                                                                                   \
            _w = _r * _s + _c;                                                                                              \
            *(result) = 2.0f * (_df + _w);                                                                                  \
        }                                                                                                                   \
    } while (0)

#endif
