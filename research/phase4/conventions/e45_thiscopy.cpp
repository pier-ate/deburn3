// E45 (esc45_thiseax): a parameter the function uses AND passes to a callee that takes it directly in a
// callee-saved register arrives in EAX and is copied (push esi; mov esi,eax), although nothing else writes ESI.
// Run: python research/phase4/conventions/run.py research/phase4/conventions/e45_thiscopy.cpp -s "@W" --dis
// Result (2026-10-11): G/H this=ESI direct; F0 this=EDI direct (no G call); F1-F4 this=EAX copied to ESI;
// F5 (pure forward) ESI direct (R3a); F7 o=ESI direct (only forwarded), this=EDI direct.
#include "core/conv.h"
void (*volatile g_fp)();
volatile int g0, g1, g2;
int g_arr[32];
struct W {
    int m0[16];
    int cnt;
    void G();      // this=ESI direct (used after calls, never written)
    void H();      // this=ESI direct, a different callee
    void F0();     // baseline: no call to G
    void F1();     // calls G once, between two uses of this
    void F2();     // calls G at the end, after a loop with two callee-saved locals
    void F3();     // F2 but G reached through a forceinline wrapper
    void F4();     // G first, then the loop
};
__declspec(noinline) void W::G() { g_fp(); g0 = m0[0]; g_fp(); g1 = m0[1]; }
__declspec(noinline) void W::H() { g_fp(); g0 = m0[2]; g_fp(); g1 = m0[3]; }
static __forceinline void CallG(W *w) { w->G(); }
void W::F0()
{
    int *p = g_arr;
    for (int i = 0; i < cnt; i++, p++) { g_fp(); *p = m0[i & 7]; }
    g2 = m0[9];
}
void W::F1()
{
    g_fp();
    g0 = m0[4];
    G();
    g2 = m0[9];
}
void W::F2()
{
    int *p = g_arr;
    for (int i = 0; i < cnt; i++, p++) { g_fp(); *p = m0[i & 7]; }
    g2 = m0[9];
    G();
    g2 = m0[10];
}
void W::F3()
{
    int *p = g_arr;
    for (int i = 0; i < cnt; i++, p++) { g_fp(); *p = m0[i & 7]; }
    g2 = m0[9];
    CallG(this);
    g2 = m0[10];
}
void W::F4()
{
    int *p = g_arr;
    G();
    for (int i = 0; i < cnt; i++, p++) { g_fp(); *p = m0[i & 7]; }
    g2 = m0[9];
}
// F5: only forwarded (R3a's one-call-site case); F7: G called on another object (only forwarded).
struct K { int a[4]; void J(); };
__declspec(noinline) void K::J() { g_fp(); g0 = a[0]; g_fp(); g1 = a[1]; g_fp(); g2 = a[2]; }
struct W2 : W { void F5(); void F7(W *o); };
void W2::F5() { g_fp(); G(); }
void W2::F7(W *o) { g_fp(); g0 = m0[4]; o->G(); g2 = m0[9]; g_fp(); g2 = m0[3]; }
extern "C" __declspec(dllexport) void HarnessEntry2(char *m)
{
    ((W2 *)(m + 0x10))->F5();
    ((W2 *)(m + 0x20))->F7((W *)(m + 0x80));
    ((K *)(m + 0x30))->J();
}
extern "C" __declspec(dllexport) void HarnessEntry(char *m)
{
    ((W *)(m + 0x10))->F0();
    ((W *)(m + 0x20))->F1();
    ((W *)(m + 0x30))->F2();
    ((W *)(m + 0x40))->F3();
    ((W *)(m + 0x50))->F4();
    ((W *)(m + 0x60))->H();
}
