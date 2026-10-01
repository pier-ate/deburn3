// Phase 1.4 harness case 3: SSE vector op with float-in-xmm0 convention, and a 4-wide sum loop.
// TARGET 0x00011610 ??D@YA?AUCVec4@@
// TARGET 0x000185c0 ?ChecksumA@CSave@@
#include <xmmintrin.h>

struct CVec4 { __m128 v; };

CVec4 operator*(const CVec4 &a, float s)
{
    CVec4 r;
    r.v = _mm_mul_ps(a.v, _mm_load1_ps(&s));
    return r;
}

struct CSlot { int words[0x3a04]; int checksum; char pad[0xea00 - 0x3a05 * 4]; };
struct CQuad { int a, b, c, d; };
struct CSave
{
    char  pad[0x1c];
    CSlot slots[2];
    int ChecksumA(int slot);
    int ChecksumB(int slot);
    int ChecksumC(int slot);
    bool VerifySignature(int slot);
    int Validate(int slot);
    int stored;
};

extern volatile int g_sink;
bool CSave::VerifySignature(int slot) { return g_sink == slot; }

int CSave::Validate(int slot)
{
    CSlot &s = slots[slot];
    if (s.words[0] != 0x10 || ChecksumA(slot) != s.checksum || !VerifySignature(slot))
        return 2;
    if (*(int *)this != s.checksum)
        return 1;
    return 0;
}

int CSave::ChecksumA(int slot)
{
    int sum = 0;
    CQuad *q = (CQuad *)slots[slot].words;
    for (int i = 0; i < 0xe81; i++)
        sum += q[i].a + q[i].b + q[i].c + q[i].d;
    return sum;
}

int CSave::ChecksumB(int slot)
{
    int sum = 0;
    int *p = slots[slot].words;
    for (int i = 0; i < 0x3a04; i += 4)
        sum += p[i] + p[i + 1] + p[i + 2] + p[i + 3];
    return sum;
}

int CSave::ChecksumC(int slot)
{
    int sum = 0;
    for (int i = 0; i < 0x3a04; i++)
        sum += slots[slot].words[i];
    return sum;
}

CSave g_save;
CVec4 g_v, g_out;
volatile float g_f;
volatile int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry(int slot)
{
    g_out = g_v * g_f;
    g_sink = g_save.Validate(slot);
}
