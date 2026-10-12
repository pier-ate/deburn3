// esc48_constsched lab12: does any loop (or any extra block) after the constant's uses keep its load at the first use?
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc48_constsched/lab12.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump Lab
struct S
{
    int a, b, c, d, e, f, g, h;
    char x, y, z, w;
    int i, j;
    int arr[64];
};
int g_n;

// u1: a fully unrolled 3-trip loop after every use of 1
__declspec(noinline) void Labu1(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->y = 1; s->z = 1;
    for (int k = 0; k < 3; k++)
        s->arr[k] = 0;
}
// u2: a rolled loop (run-time trip count) after every use of 1
__declspec(noinline) void Labu2(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->y = 1; s->z = 1;
    for (int k = 0; k < g_n; k++)
        s->arr[k] = 0;
}
// u3: an if after every use of 1
__declspec(noinline) void Labu3(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->y = 1; s->z = 1;
    if (g_n)
        s->arr[0] = 0;
}
// u4: no loop (control)
__declspec(noinline) void Labu4(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->y = 1; s->z = 1;
    s->arr[0] = 0; s->arr[1] = 0; s->arr[2] = 0;
}

// u5: a fully unrolled 5-trip loop after every use of 1
__declspec(noinline) void Labu5(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->y = 1; s->z = 1;
    for (int k = 0; k < 5; k++)
        s->arr[k] = 0;
}
// u6: a 3-trip loop with two stores per trip
__declspec(noinline) void Labu6(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->y = 1; s->z = 1;
    for (int k = 0; k < 3; k++) {
        s->arr[k] = 0;
        s->arr[k + 8] = 0;
    }
}
// u7: a 4-trip loop
__declspec(noinline) void Labu7(S *s)
{
    s->a = 0; s->b = 0; s->c = 0; s->d = 0; s->e = 0;
    s->y = 1; s->z = 1;
    for (int k = 0; k < 4; k++)
        s->arr[k] = 0;
}

S *volatile g_s;
extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    switch (which) {
    case 5: Labu5(g_s); break;
    case 6: Labu6(g_s); break;
    case 7: Labu7(g_s); break;
    case 1: Labu1(g_s); break;
    case 2: Labu2(g_s); break;
    case 3: Labu3(g_s); break;
    case 4: Labu4(g_s); break;
    }
}
