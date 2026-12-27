// deburn3 web build (wb4): the float maths functions as the native build's C library computes them.
//
// VS 2022's x86 CRT evaluates powf / sinf / cosf / tanf / atan2f / .. in double and rounds once: for every sampled
// input its powf(x, y) equals (float)pow((double)x, (double)y) and atan2f equals (float)atan2(double, double)
// (tools/x86approx.py --libm: 0 differing sample blocks), while Emscripten's musl has float versions of its own that
// differ in the last bit for ~0.06 % of powf inputs (camera tuning pow(cp, 1.2f), the gamma ramp, render/zoomblur) and 6 %
// of atan2f inputs. These definitions take the place of musl's (an object's definition wins over the libc archive).
// The double functions themselves agree with MSVC's at float precision except sin / cos / tan of |x| > ~1e6 (the
// argument reduction; no game angle is that large).
#include <math.h>

extern "C" {
float powf(float x, float y) { return (float)pow((double)x, (double)y); }
float sinf(float x) { return (float)sin((double)x); }
float cosf(float x) { return (float)cos((double)x); }
float tanf(float x) { return (float)tan((double)x); }
float atan2f(float y, float x) { return (float)atan2((double)y, (double)x); }
float atanf(float x) { return (float)atan((double)x); }
float asinf(float x) { return (float)asin((double)x); }
float acosf(float x) { return (float)acos((double)x); }
float expf(float x) { return (float)exp((double)x); }
float logf(float x) { return (float)log((double)x); }
float log10f(float x) { return (float)log10((double)x); }
}
