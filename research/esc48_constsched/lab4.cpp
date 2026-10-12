// esc48_constsched lab4: the shared constant comes from a parameter that LTCG folds (every caller passes it)
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc48_constsched/lab4.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump Lab
struct S
{
    int a, b, c, d, e, f, g, h;
    char x, y, z, w;
    int i, j;
};

// W: constant via a parameter every caller passes as 1
__declspec(noinline) void LabW(S *s, char v)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->x = 0; s->y = v; s->z = v;
    s->f = 0; s->g = 0; s->h = 0;
}
// X: constant via an int parameter, byte + dword uses (0x18D020 shape)
__declspec(noinline) void LabX(S *s, int v)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0; s->f = 0; s->g = 0; s->h = 0;
    s->x = (char)v; s->i = 0; s->j = v;
}
// Y: the zero via a parameter too
__declspec(noinline) void LabY(S *s, int zero, int one)
{
    s->a = zero; s->b = zero; s->c = zero; s->d = zero; s->e = zero; s->f = zero; s->g = zero; s->h = zero;
    s->x = (char)one; s->i = zero; s->j = one;
}

S *volatile g_s;
extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    switch (which) {
    case 0: LabW(g_s, 1); break;
    case 1: LabW(g_s, 1); break;
    case 2: LabX(g_s, 1); break;
    case 3: LabX(g_s, 1); break;
    case 4: LabY(g_s, 0, 1); break;
    case 5: LabY(g_s, 0, 1); break;
    }
}
