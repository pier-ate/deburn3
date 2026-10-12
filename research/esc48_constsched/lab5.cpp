// esc48_constsched lab5: context. Matched 0x1B3A0 (call first, then a store run) keeps `or eax,-1` at its first use.
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc48_constsched/lab5.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump Lab
struct S
{
    int a, b, c, d, e, f, g, h;
    char x, y, z, w;
    int i, j;
};
int g_sink;
__declspec(noinline) void Callee(S *s) { g_sink += s->a; }

// A2: LabA preceded by a call
__declspec(noinline) void LabA2(S *s)
{
    Callee(s);
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0; s->f = 0; s->g = 0; s->h = 0;
    s->x = 1; s->i = 0; s->j = 1;
}
// A3: LabA with a -1 group too
__declspec(noinline) void LabA3(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0;
    s->e = -1; s->f = -1; s->g = -1;
    s->h = 0;
    s->x = 1; s->i = 0; s->j = 1;
}
// A4: a loop before the store run
__declspec(noinline) void LabA4(S *s)
{
    for (int k = 0; k < g_sink; k++)
        s->a += k;
    s->b = 0; s->c = 0; s->d = 0; s->e = 0; s->f = 0; s->g = 0; s->h = 0;
    s->x = 1; s->i = 0; s->j = 1;
}
// A5: the zero stores first use ecx, the int 1 is used first as a dword
__declspec(noinline) void LabA5(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0; s->f = 0; s->g = 0; s->h = 0;
    s->j = 1; s->i = 0; s->x = 1;
}

S *volatile g_s;
extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    switch (which) {
    case 0: LabA2(g_s); break;
    case 1: LabA3(g_s); break;
    case 2: LabA4(g_s); break;
    case 3: LabA5(g_s); break;
    }
}
