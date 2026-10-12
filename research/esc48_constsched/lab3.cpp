// esc48_constsched lab3: constant type forms. Which one puts the shared constant load at its first use?
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc48_constsched/lab3.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump Lab
struct S
{
    int a, b, c, d, e, f, g, h;
    float fa, fb, fc, fd;
    char x, y, z, w;
    int i, j;
    unsigned bf0 : 1, bf1 : 1, bf2 : 1;
};
enum E { E0, E1 };
struct SE
{
    int a, b, c, d, e;
    E k, l;
    int f, g, h;
};

// P: float zeros (stored through an integer register in the game's 0xD7F00)
__declspec(noinline) void LabP(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->fa = 0.0f; s->fb = 0.0f; s->fc = 0.0f;
    s->f = 0; s->g = 0; s->h = 0;
}
// Q: float ones
__declspec(noinline) void LabQ(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->fa = 1.0f; s->fb = 1.0f; s->fc = 1.0f;
    s->f = 0; s->g = 0; s->h = 0;
}
// R: enum constants
__declspec(noinline) void LabR(SE *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->k = E1; s->l = E1;
    s->f = 0; s->g = 0; s->h = 0;
}
// U: dword ones
__declspec(noinline) void LabU(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->i = 1; s->j = 1;
    s->f = 0; s->g = 0; s->h = 0;
}
// V: dword 7s
__declspec(noinline) void LabV(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->i = 7; s->j = 7; s->g = 7;
    s->f = 0; s->h = 0;
}

S *volatile g_s;
SE *volatile g_se;
extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    switch (which) {
    case 0: LabP(g_s); break;
    case 1: LabQ(g_s); break;
    case 2: LabR(g_se); break;
    case 3: LabU(g_s); break;
    case 4: LabV(g_s); break;
    }
}
