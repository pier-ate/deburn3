// esc49_setcc lab5: sete/test with a single surviving test (0x1544C0) - second uses that die later.
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc49_setcc/lab5.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump Lab
struct M { char pad[0x62c]; char c; bool b; int n; };
int volatile g_sink;
int volatile g_mode;
__declspec(noinline) void Call(int a) { g_sink = a; }

// H: second use on a path where the value is known false
__declspec(noinline) void LabH(M *m)
{
    bool idle = m->c == 0;
    if (idle) { if (!m->b) Call(1); goto step; }
    if (!idle) Call(3);
step:
    Call(2);
}
// I: inline helper `return c == 0;` inside &&
static inline bool IsIdle(M *m) { return m->c == 0; }
__declspec(noinline) void LabI(M *m)
{
    if (IsIdle(m) && !m->b) Call(1);
    Call(2);
}
// J: the bool tested again after the join of its own if (dead on both paths only after threading)
__declspec(noinline) void LabJ(M *m)
{
    bool idle = m->c == 0;
    if (idle) { if (!m->b) Call(1); }
    else Call(3);
    if (idle) Call(4);
}
// K: bool used as a loop condition with the body breaking out
__declspec(noinline) void LabK(M *m)
{
    bool idle = m->c == 0;
    while (idle) {
        if (!m->b) Call(1);
        break;
    }
    Call(2);
}
// L: helper with if/return true/false, result in a bool local tested once
static inline bool IsIdle2(M *m) { if (m->c == 0) return true; return false; }
__declspec(noinline) void LabL(M *m)
{
    bool idle = IsIdle2(m);
    if (idle) { if (!m->b) Call(1); }
    Call(2);
}
// N: bool compared to the return value of a store chain (assignment in condition)
__declspec(noinline) void LabN(M *m)
{
    bool idle;
    if ((idle = (m->c == 0)) != false) { if (!m->b) Call(1); }
    Call(2);
}

M *volatile g_m;
extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    switch (which) {
    case 0: LabH(g_m); break;
    case 1: LabI(g_m); break;
    case 2: LabJ(g_m); break;
    case 3: LabK(g_m); break;
    case 4: LabL(g_m); break;
    case 5: LabN(g_m); break;
    }
}
