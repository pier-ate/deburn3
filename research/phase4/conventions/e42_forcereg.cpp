// E42 (esc15): forcing a stand-in parameter into a chosen register. Each function is a candidate stand-in body;
// the experiment checks which register each parameter arrives in and whether it is copied.
#include "core/conv.h"
volatile int g0, g1, g2, g3;
int g_arr[16];
volatile int g_n;
void (*volatile g_fp)();
void __fastcall FSink(int c, int d) { g0 = c + d; g_fp(); }
void *volatile pin_FSink = (void *)&FSink;
struct S {
    int m0, m1, m2, m3;
    void A1();                  // lone this, ESI/EDI taken by two loop locals -> EBX?
    void A2();                  // lone this, one loop local -> EDI?
    void A3();                  // lone this, no locals -> ESI (baseline)
    void C1(int index);         // pinned fastcall first: index=ECX, this=EDX?
    void C2();                  // lone this into the fastcall's EDX slot
    void C3(int index);         // fastcall first, then this/index reused later (copy?)
    void A4(int a);             // this=EBX direct + a in EAX + loops
    void A5();                  // as A1, but `this` not used inside the loop (low weight) -> EBX?
    void A6();                  // as A5 with three loop locals
};
void S::A1()
{
    g_fp();
    g0 = m0;
    int *p = g_arr;
    for (int n = g_n; n; n--, p++) { g_fp(); *p = m1; }
    g1 = m2;
}
void S::A2()
{
    g_fp();
    g0 = m0;
    for (int n = g_n; n; n--) { g_fp(); g2 = m1; }
    g1 = m2;
}
void S::A3() { g_fp(); g0 = m0; g_fp(); g1 = m1; }
void S::C1(int index) { FSink(index, (int)this); g_fp(); }
void S::C2() { FSink(0, (int)this); g_fp(); }
void S::C3(int index) { FSink(index, (int)this); g0 = m0 + index; g_fp(); }
void S::A4(int a)
{
    g3 = a;
    g_fp();
    g0 = m0;
    int *p = g_arr;
    for (int n = g_n; n; n--, p++) { g_fp(); *p = m1; }
    g1 = m2;
}
void S::A5()
{
    g_fp();
    g0 = m0;
    int *p = g_arr;
    for (int n = g_n; n; n--, p++) { g_fp(); *p = n; }
    g1 = m2;
    g2 = m3;
}
void S::A6()
{
    g_fp();
    g0 = m0;
    int *p = g_arr;
    for (int n = g_n; n; n--, p++) { g_fp(); *p = g1; }
    g1 = m2;
    g2 = m3;
}
__declspec(noinline) void E2(int *car, int *mgr)
{
    g0 = *mgr;
    g_fp();
    g1 = car[0];
    int *p = g_arr;
    for (int n = g_n; n; n--, p++) { g_fp(); *p = n; }
    g2 = car[2];
    g3 = car[3];
}
// B: a parameter directly in ESI / EDI
__declspec(noinline) void B1(int *a) { g_fp(); a[0] = 1; g_fp(); a[1] = 2; }               // ESI
__declspec(noinline) void B2(int *a) { for (int n = g_n; n; n--) { g_fp(); g0 = n; } a[0] = 1; g_fp(); a[1] = 2; }  // EDI?
__declspec(noinline) void B3(int *a, int *b) { g_fp(); a[0] = 1; b[0] = 1; g_fp(); a[1] = 2; b[1] = 2; } // a=EDI b=ESI
__declspec(noinline) void B4(int *b, int *a) { g_fp(); a[0] = 1; b[0] = 1; g_fp(); a[1] = 2; b[1] = 2; } // swapped decl
// D: EAX for a parameter that is not first
__declspec(noinline) void D1(int a, int b) { g0 = 1 << a; g1 = b; g_fp(); }                 // a=ECX b=EAX?
__declspec(noinline) void D2(int a, int b) { CONV_STACK(a); g1 = b; g_fp(); g0 = a; }       // a stack, b=EAX
__declspec(noinline) void D3(int a, int *b) { FSink(a, 0); g1 = *b; g_fp(); }               // a=ECX b=EAX?
// E: EBX + EAX together (0x111680: car=EBX, mgr=EAX)
__declspec(noinline) void E1(int *car, int *mgr)
{
    g0 = *mgr;
    g_fp();
    g1 = car[0];
    int *p = g_arr;
    for (int n = g_n; n; n--, p++) { g_fp(); *p = car[1]; }
    g2 = car[2];
}
S g_s;
int A[4], B[4];
extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_s.A1(); g_s.A2(); g_s.A3(); g_s.C1(g0); g_s.C2(); g_s.C3(g1); g_s.A4(g2);
    B1(A); B2(A); B3(A, B); B4(A, B);
    D1(g0, g1); D2(g2, g3); D3(g0, A);
    E1(A, B); E2(A, B); g_s.A5(); g_s.A6();
}
