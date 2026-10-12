// esc49_setcc lab2: a 0/1 flag kept in a REGISTER (0x11FE90: `cmp al,3; mov cl,1; jne; xor cl,cl`, flag tested later).
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc49_setcc/lab2.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump Lab
struct R { char pad[0x1550]; char ok; };
struct V { char pad[0x215]; unsigned char state; R *other; };
int volatile g_sink;
__declspec(noinline) void Call(int a, int b) { g_sink = a; g_sink = b; }

// A: bool f = state != 3
__declspec(noinline) void LabA(V *v)
{
    unsigned char s = v->state;
    bool f = s != 3;
    R *o = 0;
    if (s == 2) o = v->other;
    if ((s != 2 || (o && o->ok)) && f) Call(1, 0);
}
// B: default then overwrite
__declspec(noinline) void LabB(V *v)
{
    unsigned char s = v->state;
    bool f = true;
    if (s == 3) f = false;
    R *o = 0;
    if (s == 2) o = v->other;
    if ((s != 2 || (o && o->ok)) && f) Call(1, 0);
}
// C: inline helper with if/return
static inline bool NotThree(unsigned char s) { if (s == 3) return false; return true; }
__declspec(noinline) void LabC(V *v)
{
    unsigned char s = v->state;
    bool f = NotThree(s);
    R *o = 0;
    if (s == 2) o = v->other;
    if ((s != 2 || (o && o->ok)) && f) Call(1, 0);
}
// D: if/else arms that also set another variable
__declspec(noinline) void LabD(V *v)
{
    unsigned char s = v->state;
    bool f;
    R *o = 0;
    if (s == 3) f = false; else f = true;
    if (s == 2) o = v->other;
    if ((s != 2 || (o && o->ok)) && f) Call(1, 0);
}
// E: char flag via ternary of ints
__declspec(noinline) void LabE(V *v)
{
    unsigned char s = v->state;
    char f = s == 3 ? 0 : 1;
    R *o = 0;
    if (s == 2) o = v->other;
    if ((s != 2 || (o && o->ok)) && f) Call(1, 0);
}
// F: flag used in an `if` and also stored (escapes)
__declspec(noinline) void LabF(V *v)
{
    unsigned char s = v->state;
    bool f = true;
    if (s == 3) f = false;
    R *o = 0;
    if (s == 2) o = v->other;
    if (s != 2 || (o && o->ok)) { if (f) Call(1, 0); }
}
// G: two state tests nested: test 3 inside the 2 test's else
__declspec(noinline) void LabG(V *v)
{
    unsigned char s = v->state;
    bool f = true;
    if (s == 3) f = false;
    if (s == 2) {
        R *o = v->other;
        if (!o || !o->ok) return;
    }
    if (f) Call(1, 0);
}

V *volatile g_v;
extern "C" __declspec(dllexport) void HarnessEntry(int which)
{
    switch (which) {
    case 0: LabA(g_v); break;
    case 1: LabB(g_v); break;
    case 2: LabC(g_v); break;
    case 3: LabD(g_v); break;
    case 4: LabE(g_v); break;
    case 5: LabF(g_v); break;
    case 6: LabG(g_v); break;
    }
}
