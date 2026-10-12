// esc48_constsched lab9: do stores that may alias (globals, other pointers) chain the store run and keep the
// constant load at its first use?
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc48_constsched/lab9.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump Lab
struct S
{
    int a, b, c, d, e, f, g, h;
    char x, y, z, w;
    int i, j;
};
int g_x, g_y;

// p: a global store first
__declspec(noinline) void Labp(S *s)
{
    g_x = 0;
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0; s->f = 0; s->g = 0; s->h = 0;
    s->x = 1; s->i = 0; s->j = 1;
}
// q: a global store in the middle
__declspec(noinline) void Labq(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; g_x = 0; s->e = 0; s->f = 0; s->g = 0; s->h = 0;
    s->x = 1; s->i = 0; s->j = 1;
}
// r: a global store between every pair
__declspec(noinline) void Labr(S *s)
{
    s->a = 0; g_x = 0; s->b = 0; g_y = 0; s->c = 0; s->d = 0; s->e = 0; s->f = 0; s->g = 0; s->h = 0;
    s->x = 1; s->i = 0; s->j = 1;
}
// t: s stored into a global first (as the inlined Register() list insert does), then the run
__declspec(noinline) void Labt(S *s)
{
    *(S **)&g_x = s;
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0; s->f = 0; s->g = 0; s->h = 0;
    s->x = 1; s->i = 0; s->j = 1;
}

S *volatile g_s;
extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    switch (which) {
    case 0: Labp(g_s); break;
    case 1: Labq(g_s); break;
    case 2: Labr(g_s); break;
    case 3: Labt(g_s); break;
    }
}
