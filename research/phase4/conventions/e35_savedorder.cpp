// E35: callee-saved register per long-lived param (each used twice after opaque calls).
volatile int g0, g1, g2;
void (*volatile g_fp)();
#define USE2(x, g) g = x; g_fp(); g = x;
__declspec(noinline) void K1(int a) { g_fp(); USE2(a, g0) }
__declspec(noinline) void K2(int a, int b) { g_fp(); USE2(a, g0) USE2(b, g1) }
__declspec(noinline) void K2r(int a, int b) { g_fp(); USE2(b, g1) USE2(a, g0) }
__declspec(noinline) void K3(int a, int b, int c) { g_fp(); USE2(a, g0) USE2(b, g1) USE2(c, g2) }
struct S { int v; void M1(); void M2(int a); };
void S::M1() { g_fp(); USE2(v, g0) }
void S::M2(int a) { g_fp(); USE2(v, g0) USE2(a, g1) }
S g_s;
extern "C" __declspec(dllexport) void HarnessEntry() { K1(0xa); K2(0xa, 0xb); K2r(0xa, 0xb); K3(0xa, 0xb, 0xc); g_s.M1(); g_s.M2(0xa); }
