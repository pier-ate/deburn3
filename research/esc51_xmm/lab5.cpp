// esc51_xmm lab 5: what makes the long-lived zero take XMM0 in the 0x1049A0 shape (lab4 Lab_1).
// Dump with --dump Lab_
// TARGET 0x001049a0 ?Func_1049A0@@
#include <float.h>

struct T
{
    float m_5c, m_60, m_64; void *m_68; float m_6c, m_70, m_74, m_78, m_7c;
    char b52, b53; int i58; char b54, b50, b51;
};
struct R { float m_00, m_04; char pad[0x10]; char m_18; };
R g_rec[8];
float g_val[8], g_val2[8], g_val3[8];
static void (*volatile g_fp)();

#define HEAD g_fp();
#define TAIL s->m_70 = -1.0f; s->m_74 = -1.0f; s->m_7c = -1.0f; s->m_78 = -1.0f;

// zero 5 uses
__declspec(noinline) void Lab_8(T *s, void *racer, int i)
{
    HEAD
    s->m_60 = FLT_MAX; s->m_64 = FLT_MAX; s->m_68 = racer;
    s->m_5c = 0.0f; s->m_6c = 0.0f;
    TAIL
    g_rec[i].m_04 = 0.0f; g_val[i] = 0.0f; g_val2[i] = 0.0f;
}
// zero 7 uses
__declspec(noinline) void Lab_9(T *s, void *racer, int i)
{
    HEAD
    s->m_60 = FLT_MAX; s->m_64 = FLT_MAX; s->m_68 = racer;
    s->m_5c = 0.0f; s->m_6c = 0.0f;
    TAIL
    g_rec[i].m_04 = 0.0f; g_val[i] = 0.0f; g_val2[i] = 0.0f; g_val3[i] = 0.0f; g_rec[i].m_00 = 0.0f;
}
// zero stores through an inline helper
static inline void SetZ(T *s, float z) { s->m_5c = z; s->m_6c = z; }
__declspec(noinline) void Lab_10(T *s, void *racer, int i)
{
    HEAD
    s->m_60 = FLT_MAX; s->m_64 = FLT_MAX; s->m_68 = racer;
    SetZ(s, 0.0f);
    TAIL
    g_rec[i].m_04 = 0.0f; g_val[i] = 0.0f;
}
// FLT_MAX through a local
__declspec(noinline) void Lab_11(T *s, void *racer, int i)
{
    HEAD
    float big = FLT_MAX;
    s->m_60 = big; s->m_64 = big; s->m_68 = racer;
    s->m_5c = 0.0f; s->m_6c = 0.0f;
    TAIL
    g_rec[i].m_04 = 0.0f; g_val[i] = 0.0f;
}
// chained FLT_MAX
__declspec(noinline) void Lab_12(T *s, void *racer, int i)
{
    HEAD
    s->m_64 = s->m_60 = FLT_MAX; s->m_68 = racer;
    s->m_5c = 0.0f; s->m_6c = 0.0f;
    TAIL
    g_rec[i].m_04 = 0.0f; g_val[i] = 0.0f;
}
// no call
__declspec(noinline) void Lab_13(T *s, void *racer, int i)
{
    s->m_60 = FLT_MAX; s->m_64 = FLT_MAX; s->m_68 = racer;
    s->m_5c = 0.0f; s->m_6c = 0.0f;
    TAIL
    g_rec[i].m_04 = 0.0f; g_val[i] = 0.0f;
}
// zero first
__declspec(noinline) void Lab_14(T *s, void *racer, int i)
{
    HEAD
    s->m_5c = 0.0f;
    s->m_60 = FLT_MAX; s->m_64 = FLT_MAX; s->m_68 = racer;
    s->m_6c = 0.0f;
    TAIL
    g_rec[i].m_04 = 0.0f; g_val[i] = 0.0f;
}
// zero as an int-typed source value (0) and -1 as double literal
__declspec(noinline) void Lab_15(T *s, void *racer, int i)
{
    HEAD
    s->m_60 = FLT_MAX; s->m_64 = FLT_MAX; s->m_68 = racer;
    s->m_5c = 0; s->m_6c = 0;
    s->m_70 = -1; s->m_74 = -1; s->m_7c = -1; s->m_78 = -1;
    g_rec[i].m_04 = 0; g_val[i] = 0;
}

void Func_1049A0(T *s) { Lab_8(s, 0, 0); }

extern "C" __declspec(dllexport) void HarnessEntry(T *s, void *r, int i)
{
    Lab_8(s, r, i); Lab_9(s + 1, r, i); Lab_10(s + 2, r, i); Lab_11(s + 3, r, i);
    Lab_12(s + 4, r, i); Lab_13(s + 5, r, i); Lab_14(s + 6, r, i); Lab_15(s + 7, r, i);
    Func_1049A0(s);
}
