// esc49_setcc lab4: when does VC 7.1 keep `test dl,dl; sete al; test al,al; je` (a materialised bool tested
// once, 0x1544C0) instead of `test; jne`?
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc49_setcc/lab4.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump Lab
struct M { char pad[0x62c]; char c; bool b; int n; };
int volatile g_sink;
int volatile g_mode;
__declspec(noinline) void Call(int a) { g_sink = a; }

// A: bool local tested once
__declspec(noinline) void LabA(M *m)
{
    bool idle = m->c == 0;
    if (idle) { if (!m->b) Call(1); }
    Call(2);
}
// B: bool local tested twice
__declspec(noinline) void LabB(M *m)
{
    bool idle = m->c == 0;
    if (idle) { if (!m->b) Call(1); }
    Call(2);
    if (!idle) Call(3);
}
// C: bool local, then a goto into the code after its test
__declspec(noinline) void LabC(M *m)
{
    if (g_mode) goto step;
    {
        bool idle = m->c == 0;
        if (idle) { if (!m->b) Call(1); goto step; }
    }
    Call(4);
step:
    Call(2);
}
// D: bool local assigned before a switch, tested inside one case
__declspec(noinline) void LabD(M *m)
{
    bool idle = m->c == 0;
    switch (m->n) {
    case 0: Call(5); break;
    case 3: if (idle && !m->b) Call(1); break;
    }
    Call(2);
}
// E: bool local declared in a case, then a loop back edge
__declspec(noinline) void LabE(M *m)
{
    for (;;) {
        if (m->n == 0) break;
        bool idle = m->c == 0;
        if (!idle) continue;
        if (!m->b) { Call(1); break; }
        Call(6);
    }
    Call(2);
}
// F: bool stored to memory too
__declspec(noinline) void LabF(M *m)
{
    bool idle = m->c == 0;
    g_sink = idle;
    if (idle) { if (!m->b) Call(1); }
    Call(2);
}
// G: bool from a volatile-free char compare through a ternary
__declspec(noinline) void LabG(M *m)
{
    bool idle = m->c == 0 ? true : false;
    if (idle == true) { if (!m->b) Call(1); }
    Call(2);
}

M *volatile g_m;
extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    switch (which) {
    case 0: LabA(g_m); break;
    case 1: LabB(g_m); break;
    case 2: LabC(g_m); break;
    case 3: LabD(g_m); break;
    case 4: LabE(g_m); break;
    case 5: LabF(g_m); break;
    case 6: LabG(g_m); break;
    }
}
