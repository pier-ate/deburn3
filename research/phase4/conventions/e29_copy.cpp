// E29: direct callee-saved arrival vs scratch arrival + copy.
volatile int g0, g1;
void (*volatile g_fp)();
__declspec(noinline) void Clob() { g_fp(); }
// A: ESI holds a for the whole body
__declspec(noinline) void A(int *a) { Clob(); a[0] = 1; Clob(); a[1] = 1; }
// B: after a dies, a loop counter lives across calls (needs a callee-saved register too)
__declspec(noinline) void B(int *a) { Clob(); a[0] = 1; Clob(); a[1] = 1; for (int i = 0; i < g1; i++) { Clob(); g0 = i; } }
// C: two params; second dies early, a long-lived local reuses its register
__declspec(noinline) void C(int *a, int *b) { Clob(); b[0] = 2; Clob(); b[1] = 2; for (int i = 0; i < g1; i++) { Clob(); a[i] = i; } }
// D: param modified (pointer walk) across calls
__declspec(noinline) void D(int *a) { for (int i = 0; i < 4; i++) { Clob(); *a++ = i; } }
int A_[8];
extern "C" __declspec(dllexport) void HarnessEntry() { A(A_); B(A_); C(A_, A_ + 4); D(A_); }
