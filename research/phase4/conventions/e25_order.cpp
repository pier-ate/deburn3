// E25: which register each param gets, by order of use vs order of declaration.
volatile int g0, g1, g2, g3;
int g_arr[64];
__declspec(noinline) void U_abc(int a, int b, int c) { g0 = a; g1 = b; g2 = c; }
__declspec(noinline) void U_cab(int a, int b, int c) { g0 = c; g1 = a; g2 = b; }
__declspec(noinline) void U_cba(int a, int b, int c) { g0 = c; g1 = b; g2 = a; }
__declspec(noinline) void U_bca(int a, int b, int c) { g0 = b; g1 = c; g2 = a; }
__declspec(noinline) int R_b(int a, int b, int c) { g0 = a; g1 = c; return b; }          // b returned
__declspec(noinline) int S_c(int a, int b, int c) { return (a + b) << c; }               // c shift count
__declspec(noinline) void B_c(int a, int b, char c) { g_arr[a] = b; *(char *)&g_arr[b] = c; }  // c byte
__declspec(noinline) int M_ab(int a, int b) { return a * b + g0; }
__declspec(noinline) int D_ab(int a, int b) { return a / b; }                            // idiv: EDX:EAX
__declspec(noinline) int D_ba(int a, int b) { return b / a; }
__declspec(noinline) int X_ab(int *a, int b) { return a[b] + a[b + 1]; }
extern "C" __declspec(dllexport) void HarnessEntry()
{
    U_abc(0xa, 0xb, 0xc); U_cab(0xa, 0xb, 0xc); U_cba(0xa, 0xb, 0xc); U_bca(0xa, 0xb, 0xc);
    g3 = R_b(0xa, 0xb, 0xc); g3 = S_c(0xa, 0xb, 0xc); B_c(0xa, 0xb, 0xc);
    g3 = M_ab(0xa, 0xb); g3 = D_ab(0xa, 0xb); g3 = D_ba(0xa, 0xb); g3 = X_ab(g_arr, 0xb);
}
