// esc49_setcc lab3: what keeps a branch-built register flag (`mov cl,1; jne; xor cl,cl`, 0x11FE90) from being
// jump-threaded away (lab2: every if/else form threads, every value form gives setne)?
// Run: MSYS_NO_PATHCONV=1 python tools/harness.py research/esc49_setcc/lab3.cpp --flags "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL" --dump Lab
struct R { char pad[0x1550]; char ok; };
struct V { char pad[0x215]; unsigned char state; R *other; };
int volatile g_sink;
__declspec(noinline) void Call(int a, int b) { g_sink = a; g_sink = b; }

// A: switch on the state sets the flag
__declspec(noinline) void LabA(V *v)
{
    unsigned char s = v->state;
    bool f;
    switch (s) { case 3: f = false; break; default: f = true; break; }
    R *o = 0;
    if (s == 2) o = v->other;
    if ((s != 2 || (o && o->ok)) && f) Call(1, 0);
}
// B: arms with an identical extra statement (o = 0 in both)
__declspec(noinline) void LabB(V *v)
{
    unsigned char s = v->state;
    bool f;
    R *o;
    if (s == 3) { f = false; o = 0; } else { f = true; o = 0; }
    if (s == 2) o = v->other;
    if ((s != 2 || (o && o->ok)) && f) Call(1, 0);
}
// C: flag set inside the state==2 structure (else-if chain)
__declspec(noinline) void LabC(V *v)
{
    unsigned char s = v->state;
    bool f = true;
    R *o = 0;
    if (s == 3) f = false;
    else if (s == 2) o = v->other;
    if ((s != 2 || (o && o->ok)) && f) Call(1, 0);
}
// D: the flag is an int compared with the state widened
__declspec(noinline) void LabD(V *v)
{
    int s = v->state;
    int f = 1;
    if (s == 3) f = 0;
    R *o = 0;
    if (s == 2) o = v->other;
    if ((s != 2 || (o && o->ok)) && f) Call(1, 0);
}
// E: flag from a loop-free inline helper with a local and a single return
static inline bool NotThree(unsigned char s) { bool r = true; if (s == 3) r = false; return r; }
__declspec(noinline) void LabE(V *v)
{
    unsigned char s = v->state;
    bool f = NotThree(s);
    R *o = 0;
    if (s == 2) o = v->other;
    if ((s != 2 || (o && o->ok)) && f) Call(1, 0);
}
// F: the test of the flag comes first in the condition
__declspec(noinline) void LabF(V *v)
{
    unsigned char s = v->state;
    bool f = true;
    if (s == 3) f = false;
    R *o = 0;
    if (s == 2) o = v->other;
    if (f && (s != 2 || (o && o->ok))) Call(1, 0);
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
    }
}
