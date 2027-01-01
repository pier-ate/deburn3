// The float functions of the C library as the 32-bit build's library computes them: in double, rounded once. The 64-bit library has float
// versions of its own that differ in the last bit now and then, which is enough for a race to go another way. These take their place (an
// object's definition wins over a library's). Evidence: docs/research/pc-port-web.md, "Race-state parity (wb4)", 6.
#pragma function(pow, sin, cos, tan, atan2, atan, asin, acos, exp, log, log10)
extern "C" {
double pow(double, double);
double sin(double);
double cos(double);
double tan(double);
double atan2(double, double);
double atan(double);
double asin(double);
double acos(double);
double exp(double);
double log(double);
double log10(double);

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

// src/ names core/maths.h's Min this way in two files and joins them in the linker; clang leaves no function behind to join
int Min_114E0(int a, int b) { return a < b ? a : b; }
}
