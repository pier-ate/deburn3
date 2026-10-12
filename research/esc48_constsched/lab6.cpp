// esc48_constsched lab6: scheduler model check. If stores form one memory-order chain, a constant
// load's height ties the store chain only right before its first use (late); independent stores leave it first.
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc48_constsched/lab6.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump Lab
struct S
{
    int a, b, c, d, e, f, g, h;
    char x, y, z, w;
    int i, j;
};
struct SV
{
    volatile int a, b, c, d, e, f, g, h;
    volatile char x, y, z, w;
    volatile int i, j;
};

// V1: every field volatile
__declspec(noinline) void LabV1(SV *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0; s->f = 0; s->g = 0; s->h = 0;
    s->x = 1; s->i = 0; s->j = 1;
}
// V2: stores through two unrelated pointers interleaved (may alias)
__declspec(noinline) void LabV2(S *s, S *t)
{
    s->a = 0; t->b = 0; s->c = 0; t->d = 0; s->e = 0; t->f = 0; s->g = 0; t->h = 0;
    s->x = 1; s->i = 0; t->j = 1;
}
// V3: stores through an int array indexed by constants of one base (same as fields?)
__declspec(noinline) void LabV3(int *p)
{
    p[0] = 0; p[1] = 0; p[2] = 0; p[3] = 0; p[4] = 0; p[5] = 0; p[6] = 0; p[7] = 0;
    ((char *)p)[32] = 1; p[9] = 0; p[10] = 1;
}

SV *volatile g_sv;
S *volatile g_s;
S *volatile g_t;
int *volatile g_p;
extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    switch (which) {
    case 0: LabV1(g_sv); break;
    case 1: LabV2(g_s, g_t); break;
    case 2: LabV3(g_p); break;
    }
}
