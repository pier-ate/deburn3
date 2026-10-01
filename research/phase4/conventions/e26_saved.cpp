// E26: params live across a call. Uses after the call: U1 once, U2 twice, U3 three times / in a loop.
volatile int g0, g1, g2, g3;
void (*volatile g_fp)();
__declspec(noinline) void Clob() { g_fp(); }
__declspec(noinline) void L1(int a, int b, int c) { Clob(); g0 = a; g1 = b; g2 = c; }
__declspec(noinline) void L2(int a, int b, int c) { Clob(); g0 = a; g1 = b; g2 = c; Clob(); g0 = a; g1 = b; g2 = c; }
__declspec(noinline) void L3(int a, int b, int c) { for (int i = 0; i < 4; i++) { Clob(); g0 = a; g1 = b; g2 = c; } }
__declspec(noinline) void L4(int *a, int *b, int *c) { Clob(); a[0] = 1; b[0] = 2; c[0] = 3; Clob(); a[1] = 1; b[1] = 2; c[1] = 3; }
__declspec(noinline) void L5(int *a, int *b) { Clob(); a[0] = 1; b[0] = 2; Clob(); a[1] = 1; b[1] = 2; }
__declspec(noinline) void L6(int *a) { Clob(); a[0] = 1; Clob(); a[1] = 1; }
__declspec(noinline) void L7(int *a, int *b, int *c, int *d) { Clob(); a[0] = 1; b[0] = 2; c[0] = 3; d[0] = 4; Clob(); a[1] = 1; b[1] = 2; c[1] = 3; d[1] = 4; }
__declspec(noinline) void L8(int *a, int *b, int *c, int *d, int *e) { Clob(); a[0] = 1; b[0] = 2; c[0] = 3; d[0] = 4; e[0] = 5; Clob(); a[1] = 1; b[1] = 2; c[1] = 3; d[1] = 4; e[1] = 5; }
int A[8], B[8], C[8], D[8], E[8];
extern "C" __declspec(dllexport) void HarnessEntry()
{
    L1(0xa, 0xb, 0xc); L2(0xa, 0xb, 0xc); L3(0xa, 0xb, 0xc); L4(A, B, C); L5(A, B); L6(A); L7(A, B, C, D); L8(A, B, C, D, E);
}
