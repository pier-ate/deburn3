// esc48_constsched lab1: where does VC 7.1 materialise a shared constant 1 in a store run?
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc48_constsched/lab1.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump Lab
struct S
{
    int a, b, c, d, e, f, g, h;
    char x, y, z, w;
    int i, j;
};

// A: plain field stores, 1 used by a byte and a dword store at the end (0x18D020 shape)
__declspec(noinline) void LabA(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0; s->f = 0; s->g = 0; s->h = 0;
    s->x = 1; s->i = 0; s->j = 1;
}
// B: two byte stores of 1 (0xB95B0 shape)
__declspec(noinline) void LabB(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->x = 0; s->y = 1; s->z = 1;
    s->f = 0; s->g = 0; s->h = 0;
}
// C: only one use of 1
__declspec(noinline) void LabC(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->x = 0; s->y = 1;
    s->f = 0; s->g = 0; s->h = 0;
}
// D: 1 used three times
__declspec(noinline) void LabD(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->x = 0; s->y = 1; s->z = 1; s->w = 1;
    s->f = 0; s->g = 0; s->h = 0;
}

S *volatile g_s;
extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    switch (which) {
    case 0: LabA(g_s); break;
    case 1: LabB(g_s); break;
    case 2: LabC(g_s); break;
    case 3: LabD(g_s); break;
    }
}
