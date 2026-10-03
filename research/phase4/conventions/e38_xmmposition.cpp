// E38 (esc3): a float preceded by 8+ stack dwords stays on the stack (F8/V8 vs F7/V7);
// ints tolerate 9 (L9 register, L10 stack).
#include "common/xmmparam.h"
#include "common/conv.h"
volatile float g0, g1;
volatile int gi[8];
static void (*volatile g_fp)();
__declspec(noinline) void L6(int i0, int i1, int i2, int i3, int i4, int i5, int z) { gi[1] = z; g_fp(); gi[1] = z; gi[2] = i0+i1+i2+i3+i4+i5; }
__declspec(noinline) void F6(int i0, int i1, int i2, int i3, int i4, int i5, float a8) { g0 = a8; XmmBusy6(); g1 = a8; g_fp(); gi[2] = i0+i1+i2+i3+i4+i5; }
__declspec(noinline) void G6(float a8, int i0, int i1, int i2, int i3, int i4, int i5) { g0 = a8; XmmBusy6(); g1 = a8; g_fp(); gi[2] = i0+i1+i2+i3+i4+i5; }
__declspec(noinline) void L7(int i0, int i1, int i2, int i3, int i4, int i5, int i6, int z) { gi[1] = z; g_fp(); gi[1] = z; gi[2] = i0+i1+i2+i3+i4+i5+i6; }
__declspec(noinline) void F7(int i0, int i1, int i2, int i3, int i4, int i5, int i6, float a8) { g0 = a8; XmmBusy6(); g1 = a8; g_fp(); gi[2] = i0+i1+i2+i3+i4+i5+i6; }
__declspec(noinline) void G7(float a8, int i0, int i1, int i2, int i3, int i4, int i5, int i6) { g0 = a8; XmmBusy6(); g1 = a8; g_fp(); gi[2] = i0+i1+i2+i3+i4+i5+i6; }
__declspec(noinline) void L8(int i0, int i1, int i2, int i3, int i4, int i5, int i6, int i7, int z) { gi[1] = z; g_fp(); gi[1] = z; gi[2] = i0+i1+i2+i3+i4+i5+i6+i7; }
__declspec(noinline) void F8(int i0, int i1, int i2, int i3, int i4, int i5, int i6, int i7, float a8) { g0 = a8; XmmBusy6(); g1 = a8; g_fp(); gi[2] = i0+i1+i2+i3+i4+i5+i6+i7; }
__declspec(noinline) void G8(float a8, int i0, int i1, int i2, int i3, int i4, int i5, int i6, int i7) { g0 = a8; XmmBusy6(); g1 = a8; g_fp(); gi[2] = i0+i1+i2+i3+i4+i5+i6+i7; }
__declspec(noinline) void L9(int i0, int i1, int i2, int i3, int i4, int i5, int i6, int i7, int i8, int z) { gi[1] = z; g_fp(); gi[1] = z; gi[2] = i0+i1+i2+i3+i4+i5+i6+i7+i8; }
__declspec(noinline) void F9(int i0, int i1, int i2, int i3, int i4, int i5, int i6, int i7, int i8, float a8) { g0 = a8; XmmBusy6(); g1 = a8; g_fp(); gi[2] = i0+i1+i2+i3+i4+i5+i6+i7+i8; }
__declspec(noinline) void G9(float a8, int i0, int i1, int i2, int i3, int i4, int i5, int i6, int i7, int i8) { g0 = a8; XmmBusy6(); g1 = a8; g_fp(); gi[2] = i0+i1+i2+i3+i4+i5+i6+i7+i8; }
__declspec(noinline) void L10(int i0, int i1, int i2, int i3, int i4, int i5, int i6, int i7, int i8, int i9, int z) { gi[1] = z; g_fp(); gi[1] = z; gi[2] = i0+i1+i2+i3+i4+i5+i6+i7+i8+i9; }
__declspec(noinline) void F10(int i0, int i1, int i2, int i3, int i4, int i5, int i6, int i7, int i8, int i9, float a8) { g0 = a8; XmmBusy6(); g1 = a8; g_fp(); gi[2] = i0+i1+i2+i3+i4+i5+i6+i7+i8+i9; }
__declspec(noinline) void G10(float a8, int i0, int i1, int i2, int i3, int i4, int i5, int i6, int i7, int i8, int i9) { g0 = a8; XmmBusy6(); g1 = a8; g_fp(); gi[2] = i0+i1+i2+i3+i4+i5+i6+i7+i8+i9; }
extern "C" __declspec(dllexport) void HarnessEntry(float x, int i)
{
    L6(i, i, i, i, i, i, 5);
    F6(i, i, i, i, i, i, x);
    G6(x, i, i, i, i, i, i);
    L7(i, i, i, i, i, i, i, 5);
    F7(i, i, i, i, i, i, i, x);
    G7(x, i, i, i, i, i, i, i);
    L8(i, i, i, i, i, i, i, i, 5);
    F8(i, i, i, i, i, i, i, i, x);
    G8(x, i, i, i, i, i, i, i, i);
    L9(i, i, i, i, i, i, i, i, i, 5);
    F9(i, i, i, i, i, i, i, i, i, x);
    G9(x, i, i, i, i, i, i, i, i, i);
    L10(i, i, i, i, i, i, i, i, i, i, 5);
    F10(i, i, i, i, i, i, i, i, i, i, x);
    G10(x, i, i, i, i, i, i, i, i, i, i);
}
