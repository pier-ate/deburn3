// E01: how many int args go in registers, simple leaf bodies, one call site each.
volatile int g0, g1, g2, g3, g4, g5;
__declspec(noinline) void F1(int a) { g0 = a; }
__declspec(noinline) void F2(int a, int b) { g0 = a; g1 = b; }
__declspec(noinline) void F3(int a, int b, int c) { g0 = a; g1 = b; g2 = c; }
__declspec(noinline) void F4(int a, int b, int c, int d) { g0 = a; g1 = b; g2 = c; g3 = d; }
__declspec(noinline) void F5(int a, int b, int c, int d, int e) { g0 = a; g1 = b; g2 = c; g3 = d; g4 = e; }
__declspec(noinline) void F6(int a, int b, int c, int d, int e, int f) { g0 = a; g1 = b; g2 = c; g3 = d; g4 = e; g5 = f; }
extern "C" __declspec(dllexport) void HarnessEntry()
{
    F1(0x101);
    F2(0x201, 0x202);
    F3(0x301, 0x302, 0x303);
    F4(0x401, 0x402, 0x403, 0x404);
    F5(0x501, 0x502, 0x503, 0x504, 0x505);
    F6(0x601, 0x602, 0x603, 0x604, 0x605, 0x606);
}
