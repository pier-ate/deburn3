// esc48_constsched lab2: which source form makes the shared constant 1 load sit at its first use?
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc48_constsched/lab2.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump Lab
struct S
{
    int a, b, c, d, e, f, g, h;
    char x, y, z, w;
    int i, j;
    void SetFlags() { y = 1; z = 1; }
    void SetFlag(char v) { y = v; z = v; }
};
struct T
{
    int pad[8];
    char x, y, z, w;
    int i, j;
};
int *volatile g_q;

// E: a store through an unrelated pointer right before the 1 stores
__declspec(noinline) void LabE(S *s, int *q)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->x = 0; *q = 0; s->y = 1; s->z = 1;
    s->f = 0; s->g = 0; s->h = 0;
}
// F: the 1 stores in an inlined member
__declspec(noinline) void LabF(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->x = 0; s->SetFlags();
    s->f = 0; s->g = 0; s->h = 0;
}
// K: inlined member with the constant as argument
__declspec(noinline) void LabK(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->x = 0; s->SetFlag(1);
    s->f = 0; s->g = 0; s->h = 0;
}
// M: the 1 stores through a second (cast) pointer to the same object
__declspec(noinline) void LabM(S *s)
{
    T *t = (T *)s;
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->x = 0; t->y = 1; t->z = 1;
    s->f = 0; s->g = 0; s->h = 0;
}
// N: every store through the cast pointer except the first block
__declspec(noinline) void LabN(S *s)
{
    T *t = (T *)s;
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    t->x = 0; t->y = 1; t->z = 1;
    s->f = 0; s->g = 0; s->h = 0;
}
// G: the second 1 copied from the first field
__declspec(noinline) void LabG(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->x = 0; s->y = 1; s->z = s->y;
    s->f = 0; s->g = 0; s->h = 0;
}

S *volatile g_s;
extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    switch (which) {
    case 0: LabE(g_s, g_q); break;
    case 1: LabF(g_s); break;
    case 2: LabK(g_s); break;
    case 3: LabM(g_s); break;
    case 4: LabN(g_s); break;
    case 5: LabG(g_s); break;
    }
}
