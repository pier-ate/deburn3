// esc48_constsched lab7: constants that only appear after loop unrolling (matched 0x2D3A0 CSeries::ResetStandings
// keeps every unrolled induction value at its first use: mov dl,1 / mov dl,2 ...).
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc48_constsched/lab7.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump Lab
struct S
{
    int a, b, c, d, e, f, g, h;
    char x, fl[3];
    int i, j;
};

// L1: the 1 is the induction value of a one-trip loop
__declspec(noinline) void LabL1(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0; s->f = 0; s->g = 0; s->h = 0;
    for (int k = 1; k < 2; k++) {
        s->x = (char)k; s->i = 0; s->j = k;
    }
}
// L3: a literal 1 stored by an unrolled two-trip loop
__declspec(noinline) void LabL3(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->x = 0;
    for (int k = 0; k < 2; k++)
        s->fl[k] = 1;
    s->f = 0; s->g = 0; s->h = 0;
}
// L4: descending
__declspec(noinline) void LabL4(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->x = 0;
    for (int k = 1; k >= 0; k--)
        s->fl[k] = 1;
    s->f = 0; s->g = 0; s->h = 0;
}
// L5: literal 1, three stores before, stored by an unrolled loop of int fields
__declspec(noinline) void LabL5(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0; s->f = 0;
    for (int *q = &s->i; q <= &s->j; q++)
        *q = 1;
    s->g = 0; s->h = 0;
}

S *volatile g_s;
extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    switch (which) {
    case 0: LabL1(g_s); break;
    case 1: LabL3(g_s); break;
    case 2: LabL4(g_s); break;
    case 3: LabL5(g_s); break;
    }
}
