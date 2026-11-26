// Differential test driver for the no-asm configuration (tools/portnoasm.py --diff): runs every kernel of
// kernels.inc in config A (the inline asm) and config B (the no-asm C) over the same inputs and compares the outputs
// bit for bit. Float results that differ are measured in ulps; NaN results that differ only in payload / sign are
// counted apart. Usage: noasm_diff.exe [samples-per-kernel] [kernel-substring]
#include <float.h>
#include <limits.h>
#include <xmmintrin.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { D_ANGLE, D_ANY, D_INT, D_VEC, D_SMALLINT, D_FRUSTUM };
struct KernelRow { const char *name; void (*fn)(const float *, float *); int nin, nout, domain, intout; };
extern "C" const KernelRow KERNELS_A[];
extern "C" const KernelRow KERNELS_B[];

static unsigned long long g_s = 0x9E3779B97F4A7C15ull;
static unsigned R32() { g_s ^= g_s << 13; g_s ^= g_s >> 7; g_s ^= g_s << 17; return (unsigned)(g_s >> 16); }
static float Uni(float lo, float hi) { return lo + (hi - lo) * (float)((R32() & 0xFFFFFF) / 16777216.0); }
static float FromBits(unsigned u) { float f; memcpy(&f, &u, 4); return f; }
static unsigned Bits(float f) { unsigned u; memcpy(&u, &f, 4); return u; }

static const float kSpecial[] = {
    0.0f, -0.0f, 1.0f, -1.0f, 0.5f, -0.5f, 1.5f, -1.5f, 2.5f, -2.5f, FLT_MIN, -FLT_MIN, 1e-40f, -1e-40f, FLT_MAX,
    -FLT_MAX, 2147483648.0f, -2147483648.0f, 2147483520.0f, -2147483520.0f, 9.2233720e18f, -9.2233720e18f, 1e10f, -1e10f,
    3.1415927f, -3.1415927f, 1.5707964f, 6.2831855f, 1e5f, 1e7f, 16777216.0f, 1.5258789e-05f, -1.5258789e-05f,
    1.5258788e-05f, 0.99999994f, 1.0000001f, 20.0f, -20.0f };
static float Special()
{
    unsigned k = R32() % (sizeof kSpecial / sizeof kSpecial[0] + 4);
    if (k < sizeof kSpecial / sizeof kSpecial[0])
        return kSpecial[k];
    static const unsigned nans[4] = { 0x7FC00000u, 0xFFC00000u, 0x7F800000u, 0xFF800000u };   // qNaN, -qNaN, +inf, -inf
    return FromBits(nans[k - sizeof kSpecial / sizeof kSpecial[0]]);
}

static void Fill(float *in, int n, int domain)
{
    for (int i = 0; i < n; i++) {
        unsigned p = R32() % 100;
        float f;
        switch (domain) {
        case D_ANGLE:
            f = p < 55 ? Uni(-6.2831855f, 6.2831855f) : p < 80 ? Uni(-100.0f, 100.0f) : p < 92 ? Uni(-1e4f, 1e4f) : Special();
            break;
        case D_ANY:
            f = p < 40 ? Uni(-10.0f, 10.0f) : p < 60 ? Uni(-1e6f, 1e6f) : p < 75 ? FromBits(R32() ^ (R32() << 16))
              : p < 85 && i ? in[R32() % i] : Special();
            break;
        case D_INT: {
            static const int kInts[6] = { INT_MIN, INT_MAX, 0, -1, 1, INT_MIN + 1 };
            int v = p < 50 ? (int)(R32() % 2001) - 1000 : p < 80 ? (int)(R32() ^ (R32() << 16))
                  : p < 90 && i ? 0 : kInts[R32() % 6];
            if (p >= 80 && p < 90 && i) { memcpy(&v, &in[R32() % i], 4); }
            memcpy(&f, &v, 4);
            break;
        }
        case D_VEC:
            f = p < 75 ? Uni(-100.0f, 100.0f) : p < 85 ? Special() : p < 97 && i >= 4 ? in[i - 4] : Uni(-1.0f, 1.0f);
            break;
        case D_SMALLINT:
            f = i >= 4 && p < 50 ? in[i - 4] : (float)(int)(R32() % 3) * (R32() & 1 ? 1.0f : -1.0f);
            break;
        default:   // D_FRUSTUM: plane rows and corners in a small cube, some exact zeros
            f = p < 90 ? Uni(-2.0f, 2.0f) : p < 95 ? 0.0f : -0.0f;
            break;
        }
        in[i] = f;
    }
}

static long long Ord(float f)
{
    int i;
    memcpy(&i, &f, 4);
    return i < 0 ? -(long long)(i & 0x7FFFFFFF) : (long long)i;
}

int main(int argc, char **argv)
{
    long samples = argc > 1 ? atol(argv[1]) : 200000;
    const char *only = argc > 2 && strcmp(argv[2], "-") ? argv[2] : 0;
    if (argc > 3 && !strcmp(argv[3], "game")) {
        // the floating-point environment the game runs in: src/assets/assets_001.cpp sets the x87 precision to 24
        // bits and denormal flushing (_controlfp(_PC_24 / _DN_FLUSH): on x86 the latter also sets the SSE DAZ bit),
        // and port/rw/driver/xbox/xbdevice.cpp sets SSE flush-to-zero, as the Xbox driver does
        unsigned cw;
        __control87_2(_PC_24, _MCW_PC, &cw, 0);
        _controlfp(_DN_FLUSH, _MCW_DN);
        _mm_setcsr(_mm_getcsr() | 0x8000);
        printf("game FP environment: x87 precision 24 bits, MXCSR %08X\n", _mm_getcsr());
    }
    int bad_kernels = 0;
    printf("%-28s %9s %8s %8s %8s %8s  %s\n", "kernel", "samples", "diffs", "nan-only", "1ulp", ">1ulp", "max ulp / first difference");
    for (int k = 0; KERNELS_A[k].name; k++) {
        const KernelRow &a = KERNELS_A[k], &b = KERNELS_B[k];
        if (only && !strstr(a.name, only))
            continue;
        long n = a.domain == D_VEC || a.domain == D_FRUSTUM ? samples / 4 : samples;
        long diffs = 0, nanonly = 0, one = 0, more = 0, inrange_diffs = 0;
        long long maxulp = 0;
        char first[400] = "";
        float in[64], oa[64], ob[64];
        for (long s = 0; s < n; s++) {
            Fill(in, a.nin, a.domain);
            memset(oa, 0, sizeof oa);
            memset(ob, 0, sizeof ob);
            a.fn(in, oa);
            b.fn(in, ob);
            bool any = false, real = false;
            for (int j = 0; j < a.nout; j++) {
                if (Bits(oa[j]) == Bits(ob[j]))
                    continue;
                any = true;
                if (!a.intout && oa[j] != oa[j] && ob[j] != ob[j])
                    continue;                                   // both NaN
                real = true;
                if (!a.intout && oa[j] == oa[j] && ob[j] == ob[j] && !isinf(oa[j]) && !isinf(ob[j])) {
                    long long u = llabs(Ord(oa[j]) - Ord(ob[j]));
                    if (u > maxulp) maxulp = u;
                    if (u == 1) one++; else more++;
                } else {
                    more++;
                    maxulp = maxulp < (1ll << 40) ? (1ll << 40) : maxulp;   // NaN / inf vs a number
                }
            }
            if (any && !real)
                nanonly++;
            if (real) {
                diffs++;
                bool inrange = true;   // every input a number below 2^63 (the x87 operand range)
                for (int j = 0; j < a.nin; j++)
                    if (!(fabsf(in[j]) < 9.2233720e18f))
                        inrange = false;
                if (inrange && !a.intout && a.domain != D_INT)
                    inrange_diffs++;
                if (!first[0]) {
                    int o = sprintf(first, "in");
                    for (int j = 0; j < a.nin && j < 6; j++) o += sprintf(first + o, " %.9g(%08X)", in[j], Bits(in[j]));
                    for (int j = 0; j < a.nout && j < 4; j++)
                        o += sprintf(first + o, " | out%d A %.9g(%08X) B %.9g(%08X)", j, oa[j], Bits(oa[j]), ob[j], Bits(ob[j]));
                }
            }
        }
        if (diffs) bad_kernels++;
        printf("%-28s %9ld %8ld %8ld %8ld %8ld  ", a.name, n, diffs, nanonly, one, more);
        if (diffs)
            printf("%s%lld; %ld with every input below 2^63; %s\n", maxulp >= (1ll << 40) ? "nan/inf vs number " : "",
                   maxulp >= (1ll << 40) ? 0 : maxulp, inrange_diffs, first);
        else
            printf("-\n");
    }
    printf("%d kernels with differences\n", bad_kernels);
    return 0;
}
