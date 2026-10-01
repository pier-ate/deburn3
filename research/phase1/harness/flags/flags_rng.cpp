// Flags case: 0x48760, a 2-word additive RNG returning a float in [0,1) via x87.
// this in EAX; returns float in ST0 (callers continue in x87: `fmul [k]; fstp`).
// TARGET 0x00048760 ?Float@CRandom@@

// NOINL is empty normally. The flag matrix defines it as __declspec(noinline) for /Ob2 runs,
// so that the targets survive as functions.
#ifndef NOINL
#define NOINL
#endif

struct CRandom
{
    int a, b;
    float Float();
};

float g_randScale;          // 0x54F46C (BSS, set by a dynamic initialiser)
float g_k1 = 1.2f, g_k2 = 0.6f;
CRandom g_rng[2];
float g_out[4];

NOINL float CRandom::Float()
{
    a = (a << 16) + (a >> 16) + b;
    b = a + b;
    return (float)(unsigned)a * g_randScale;
}

static inline float Clamp(float v, float lo, float hi)
{ return v < lo ? lo : (v > hi ? hi : v); }

extern "C" __declspec(dllexport) void HarnessEntry(int i)
{
    g_out[0] = g_rng[i].Float() * g_k1;
    g_out[1] = g_rng[1].Float() * 1.2f;
    g_out[2] = g_out[2] - g_rng[0].Float() * g_k2;
}
