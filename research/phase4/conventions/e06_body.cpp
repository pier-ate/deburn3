// E06: body shape vs which params get registers. One call site each with distinct constants.
volatile int g0, g1, g2, g3;
int g_arr[64];
void (*volatile g_fp)();
__declspec(noinline) void Clob() { g_fp(); }            // pinned-like external effect: clobbers eax/ecx/edx
// A: c used once at the start
__declspec(noinline) int A(int *a, int *b, int c) { int *e = a + c; while (a < e) *a++ = *b++; return 0; }
// B: c used only at the end
__declspec(noinline) void B(int *a, int *b, int c) { for (int i = 0; i < 8; i++) a[i] = b[i] * b[i + 1]; g0 = c; }
// C: c live across a call
__declspec(noinline) void C(int a, int b, int c) { g0 = a; g1 = b; Clob(); g2 = c; }
// D: all live across a call
__declspec(noinline) void D(int a, int b, int c) { Clob(); g0 = a; g1 = b; g2 = c; }
// E: high pressure body, c used once in the middle
__declspec(noinline) void E(int *a, int *b, int c)
{
    int x0 = a[0], x1 = a[1], x2 = a[2], x3 = a[3], x4 = b[0], x5 = b[1];
    for (int i = 0; i < 16; i++) { x0 += x1 * i; x1 ^= x2; x2 += x3; x3 -= x4; x4 += x5; x5 ^= x0; }
    a[0] = x0 + c; a[1] = x1; a[2] = x2; a[3] = x3; b[0] = x4; b[1] = x5;
}
// F: c only needed as a byte (shift count -> wants CL)
__declspec(noinline) int F(int a, int b, int c) { return (a << c) + (b >> c); }
// G: one param unused
__declspec(noinline) void G(int a, int b, int c) { g0 = a; g2 = c; }
// H: param used only in a loop bound held in memory
__declspec(noinline) void H(int *a, int c, int d) { for (int i = 0; i < c; i++) a[i] = d; }
extern "C" __declspec(dllexport) void HarnessEntry()
{
    A(g_arr, g_arr + 8, 0x3);
    B(g_arr, g_arr + 16, 0x303);
    C(0x301, 0x302, 0x303);
    D(0x301, 0x302, 0x303);
    E(g_arr, g_arr + 32, 0x303);
    g0 = F(0x301, 0x302, 3);
    G(0x301, 0x302, 0x303);
    H(g_arr, 0x302, 0x303);
}
