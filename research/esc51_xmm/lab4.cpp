// esc51_xmm lab 4: straight-line constant stores (0x1049A0 shape): which constant gets which XMM.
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
float g_val[8];
int g_fa[8], g_fb[8];
static void (*volatile g_fp)();

// game order, as src
__declspec(noinline) void Lab_1(T *s, void *racer, int i)
{
    g_fp();
    s->m_60 = FLT_MAX; s->m_64 = FLT_MAX; s->m_68 = racer;
    s->m_5c = 0.0f; s->m_6c = 0.0f;
    s->m_70 = -1.0f; s->m_74 = -1.0f; s->m_7c = -1.0f; s->m_78 = -1.0f;
    g_rec[i].m_04 = 0.0f;
    g_val[i] = 0.0f;
}
// no later zero uses
__declspec(noinline) void Lab_2(T *s, void *racer, int i)
{
    g_fp();
    s->m_60 = FLT_MAX; s->m_64 = FLT_MAX; s->m_68 = racer;
    s->m_5c = 0.0f; s->m_6c = 0.0f;
    s->m_70 = -1.0f; s->m_74 = -1.0f; s->m_7c = -1.0f; s->m_78 = -1.0f;
    g_fa[i] = 3;
}
// FLT_MAX used 4 times
__declspec(noinline) void Lab_3(T *s, void *racer, int i)
{
    g_fp();
    s->m_60 = FLT_MAX; s->m_64 = FLT_MAX; s->m_68 = racer;
    s->m_5c = 0.0f; s->m_6c = 0.0f;
    s->m_70 = -1.0f; s->m_74 = -1.0f; s->m_7c = -1.0f; s->m_78 = -1.0f;
    g_rec[i].m_04 = FLT_MAX;
    g_val[i] = FLT_MAX;
}
// -1 used once
__declspec(noinline) void Lab_4(T *s, void *racer, int i)
{
    g_fp();
    s->m_60 = FLT_MAX; s->m_64 = FLT_MAX; s->m_68 = racer;
    s->m_5c = 0.0f; s->m_6c = 0.0f;
    s->m_70 = -1.0f;
    g_rec[i].m_04 = 0.0f;
    g_val[i] = 0.0f;
}
// two constants only: FLT_MAX x2 then zero x2
__declspec(noinline) void Lab_5(T *s, void *racer, int i)
{
    g_fp();
    s->m_60 = FLT_MAX; s->m_64 = FLT_MAX; s->m_68 = racer;
    s->m_5c = 0.0f; s->m_6c = 0.0f;
}
// two constants: FLT_MAX x2 then 2.0 x2
__declspec(noinline) void Lab_6(T *s, void *racer, int i)
{
    g_fp();
    s->m_60 = FLT_MAX; s->m_64 = FLT_MAX; s->m_68 = racer;
    s->m_5c = 2.0f; s->m_6c = 2.0f;
}
// two constants: FLT_MAX x2 then zero x3
__declspec(noinline) void Lab_7(T *s, void *racer, int i)
{
    g_fp();
    s->m_60 = FLT_MAX; s->m_64 = FLT_MAX; s->m_68 = racer;
    s->m_5c = 0.0f; s->m_6c = 0.0f; s->m_70 = 0.0f;
}

void Func_1049A0(T *s) { Lab_1(s, 0, 0); }

extern "C" __declspec(dllexport) void HarnessEntry(T *s, void *r, int i)
{
    Lab_1(s, r, i); Lab_2(s + 1, r, i); Lab_3(s + 2, r, i); Lab_4(s + 3, r, i);
    Lab_5(s + 4, r, i); Lab_6(s + 5, r, i); Lab_7(s + 6, r, i);
    Func_1049A0(s);
}
