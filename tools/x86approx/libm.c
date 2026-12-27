// tools/x86approx/libm.c (wb4): the C library maths the game calls, as the game uses them (float in, float out),
// over a sample of every float in the useful range. Built natively (VS 2022 x86, the port's CRT) and for
// WebAssembly (Emscripten's musl) by tools/x86approx.py --libm; the two outputs are compared there.
//   libm            -> one line per function: name, the FNV hash of each of 256 blocks of the sample
//   libm F BLOCK    -> every input of block BLOCK of function F whose result is listed (for a diff)
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static float U2F(unsigned u) { float f; memcpy(&f, &u, 4); return f; }
static unsigned F2U(float f) { unsigned u; memcpy(&u, &f, 4); return u; }

// the game's forms (include/core/maths.h no-asm: (float)sin((double)x); ai/aiplanner (float)acos; camera pow(float, 1.2f)
// = powf; graphicsmgr powf(x, 0.95f); render/zoomblur powf(x, -1.25f); audio log10 (double))
static float f_sin(float x) { return (float)sin((double)x); }
static float f_cos(float x) { return (float)cos((double)x); }
static float f_tan(float x) { return (float)tan((double)x); }
static float f_atan2a(float x) { return (float)atan2((double)x, 1.0); }
static float f_atan2b(float x) { return (float)atan2(1.0, (double)x); }
static float f_atan2c(float x) { return (float)atan2((double)x, (double)(x * 0.75f - 3.0f)); }
static float f_acos(float x) { return (float)acos((double)x); }
static float f_asin(float x) { return (float)asin((double)x); }
static float f_pow12(float x) { return powf(x, 1.2f); }
static float f_pow095(float x) { return powf(x, 0.95f); }
static float f_powm125(float x) { return powf(x, -1.25f); }
static float f_pow2(float x) { return (float)pow(2.0, (double)x); }
static float f_log10(float x) { return (float)log10((double)x); }
static float f_sinf(float x) { return sinf(x); }
static float f_cosf(float x) { return cosf(x); }
static float f_tanf(float x) { return tanf(x); }
static float f_atan2f(float x) { return atan2f(x, 1.5f); }
static float f_sqrt(float x) { return (float)sqrt((double)x); }
// candidate implementations for the web build (compared with the native build's float functions)
static float f_pow12d(float x) { return (float)pow((double)x, (double)1.2f); }
static float f_pow095d(float x) { return (float)pow((double)x, (double)0.95f); }
static float f_powm125d(float x) { return (float)pow((double)x, (double)-1.25f); }
static float f_atan2fd(float x) { return (float)atan2((double)x, 1.5); }
static float f_expf(float x) { return expf(x * 0.001f); }
static float f_expfd(float x) { return (float)exp((double)(x * 0.001f)); }
static float f_logf(float x) { return logf(x); }
static float f_logfd(float x) { return (float)log((double)x); }
static float f_acosf(float x) { return acosf(x); }
static float f_atanf(float x) { return atanf(x); }
static float f_atanfd(float x) { return (float)atan((double)x); }
static float f_log10f(float x) { return log10f(x); }
static float f_fmod(float x) { return (float)fmod((double)x, 6.283185307179586); }

static const struct { const char *name; float (*fn)(float); } kFns[] = {
    {"sin", f_sin}, {"cos", f_cos}, {"tan", f_tan}, {"atan2a", f_atan2a}, {"atan2b", f_atan2b},
    {"atan2c", f_atan2c}, {"acos", f_acos}, {"asin", f_asin}, {"pow12", f_pow12}, {"pow095", f_pow095},
    {"powm125", f_powm125}, {"pow2", f_pow2}, {"log10", f_log10}, {"sinf", f_sinf}, {"cosf", f_cosf},
    {"tanf", f_tanf}, {"atan2f", f_atan2f}, {"sqrt", f_sqrt}, {"fmod", f_fmod},
    {"pow12d", f_pow12d}, {"pow095d", f_pow095d}, {"powm125d", f_powm125d}, {"atan2fd", f_atan2fd},
    {"expf", f_expf}, {"expfd", f_expfd}, {"logf", f_logf}, {"logfd", f_logfd}, {"acosf", f_acosf},
    {"atanf", f_atanf}, {"atanfd", f_atanfd}, {"log10f", f_log10f},
};

// the sample: |x| from 2^-40 to 2^30 (exponents 87..157), both signs, every STEP-th mantissa; block = 256 slices
#define STEP 37
#define E0 87
#define E1 157

static unsigned Input(unsigned long long i)
{
    unsigned long long per = ((1u << 23) + STEP - 1) / STEP;
    unsigned m = (unsigned)(i % per) * STEP;
    unsigned long long r = i / per;
    unsigned e = E0 + (unsigned)(r % (E1 - E0 + 1));
    unsigned s = (unsigned)(r / (E1 - E0 + 1)) & 1;
    return (s << 31) | (e << 23) | m;
}

int main(int argc, char **argv)
{
    unsigned long long per = ((1u << 23) + STEP - 1) / STEP, n = per * (E1 - E0 + 1) * 2;
    if (argc >= 3) {
        unsigned long long b = strtoull(argv[2], 0, 10);
        for (unsigned f = 0; f < sizeof kFns / sizeof kFns[0]; f++) {
            if (strcmp(kFns[f].name, argv[1]))
                continue;
            for (unsigned long long i = n * b / 256; i < n * (b + 1) / 256; i++) {
                unsigned x = Input(i);
                printf("%08X %08X\n", x, F2U(kFns[f].fn(U2F(x))));
            }
        }
        return 0;
    }
    for (unsigned f = 0; f < sizeof kFns / sizeof kFns[0]; f++) {
        printf("%s", kFns[f].name);
        for (unsigned b = 0; b < 256; b++) {
            unsigned h = 2166136261u;
            for (unsigned long long i = n * b / 256; i < n * (b + 1) / 256; i++) {
                unsigned r = F2U(kFns[f].fn(U2F(Input(i))));
                if ((r & 0x7F800000u) == 0x7F800000u && (r & 0x7FFFFFu))
                    r = 0x7FC00000u;                    // NaN payloads / signs differ by design: not counted
                h = (h ^ r) * 16777619u;
            }
            printf(" %08X", h);
        }
        printf("\n");
        fflush(stdout);
    }
    return 0;
}
