// E40 (esc3): a float forwarded to a callee's XMM register: W<n> (ints passed on first) keep f in XMM6 up to
// 7 stack dwords before it (W10), stack at 9 (W11); V8+ (ints used after) stack.
#include "common/xmmparam.h"
#include "common/conv.h"
volatile float g0, g1;
volatile int gi[8];
static void (*volatile g_fp)();
__declspec(noinline) void X(float f) { g0 = f; XmmBusy6(); g1 = f; g_fp(); }
__declspec(noinline) void Y(int a, int b, int c, int d, int e, int f2, int g, int h, int i, int j, int k, int l) { CONV_STACK(a);CONV_STACK(b);CONV_STACK(c);CONV_STACK(d);CONV_STACK(e);CONV_STACK(f2);CONV_STACK(g);CONV_STACK(h);CONV_STACK(i);CONV_STACK(j);CONV_STACK(k);CONV_STACK(l); g_fp(); gi[0]=a+b+c+d+e+f2+g+h+i+j+k+l; }
__declspec(noinline) void W4(int i0, int i1, int i2, int i3, float f) { Y(i0, i1, i2, i3, 0, 0, 0, 0, 0, 0, 0, 0); X(f); }
__declspec(noinline) void V4(int i0, int i1, int i2, int i3, float f) { X(f); Y(i0, i1, i2, i3, 0, 0, 0, 0, 0, 0, 0, 0); }
__declspec(noinline) void W5(int i0, int i1, int i2, int i3, int i4, float f) { Y(i0, i1, i2, i3, i4, 0, 0, 0, 0, 0, 0, 0); X(f); }
__declspec(noinline) void V5(int i0, int i1, int i2, int i3, int i4, float f) { X(f); Y(i0, i1, i2, i3, i4, 0, 0, 0, 0, 0, 0, 0); }
__declspec(noinline) void W6(int i0, int i1, int i2, int i3, int i4, int i5, float f) { Y(i0, i1, i2, i3, i4, i5, 0, 0, 0, 0, 0, 0); X(f); }
__declspec(noinline) void V6(int i0, int i1, int i2, int i3, int i4, int i5, float f) { X(f); Y(i0, i1, i2, i3, i4, i5, 0, 0, 0, 0, 0, 0); }
__declspec(noinline) void W7(int i0, int i1, int i2, int i3, int i4, int i5, int i6, float f) { Y(i0, i1, i2, i3, i4, i5, i6, 0, 0, 0, 0, 0); X(f); }
__declspec(noinline) void V7(int i0, int i1, int i2, int i3, int i4, int i5, int i6, float f) { X(f); Y(i0, i1, i2, i3, i4, i5, i6, 0, 0, 0, 0, 0); }
__declspec(noinline) void W8(int i0, int i1, int i2, int i3, int i4, int i5, int i6, int i7, float f) { Y(i0, i1, i2, i3, i4, i5, i6, i7, 0, 0, 0, 0); X(f); }
__declspec(noinline) void V8(int i0, int i1, int i2, int i3, int i4, int i5, int i6, int i7, float f) { X(f); Y(i0, i1, i2, i3, i4, i5, i6, i7, 0, 0, 0, 0); }
__declspec(noinline) void W9(int i0, int i1, int i2, int i3, int i4, int i5, int i6, int i7, int i8, float f) { Y(i0, i1, i2, i3, i4, i5, i6, i7, i8, 0, 0, 0); X(f); }
__declspec(noinline) void V9(int i0, int i1, int i2, int i3, int i4, int i5, int i6, int i7, int i8, float f) { X(f); Y(i0, i1, i2, i3, i4, i5, i6, i7, i8, 0, 0, 0); }
__declspec(noinline) void W10(int i0, int i1, int i2, int i3, int i4, int i5, int i6, int i7, int i8, int i9, float f) { Y(i0, i1, i2, i3, i4, i5, i6, i7, i8, i9, 0, 0); X(f); }
__declspec(noinline) void V10(int i0, int i1, int i2, int i3, int i4, int i5, int i6, int i7, int i8, int i9, float f) { X(f); Y(i0, i1, i2, i3, i4, i5, i6, i7, i8, i9, 0, 0); }
__declspec(noinline) void W11(int i0, int i1, int i2, int i3, int i4, int i5, int i6, int i7, int i8, int i9, int i10, float f) { Y(i0, i1, i2, i3, i4, i5, i6, i7, i8, i9, i10, 0); X(f); }
__declspec(noinline) void V11(int i0, int i1, int i2, int i3, int i4, int i5, int i6, int i7, int i8, int i9, int i10, float f) { X(f); Y(i0, i1, i2, i3, i4, i5, i6, i7, i8, i9, i10, 0); }
extern "C" __declspec(dllexport) void HarnessEntry(float x, int i)
{
    W4(i, i, i, i, x);
    V4(i, i, i, i, x);
    W5(i, i, i, i, i, x);
    V5(i, i, i, i, i, x);
    W6(i, i, i, i, i, i, x);
    V6(i, i, i, i, i, i, x);
    W7(i, i, i, i, i, i, i, x);
    V7(i, i, i, i, i, i, i, x);
    W8(i, i, i, i, i, i, i, i, x);
    V8(i, i, i, i, i, i, i, i, x);
    W9(i, i, i, i, i, i, i, i, i, x);
    V9(i, i, i, i, i, i, i, i, i, x);
    W10(i, i, i, i, i, i, i, i, i, i, x);
    V10(i, i, i, i, i, i, i, i, i, i, x);
    W11(i, i, i, i, i, i, i, i, i, i, i, x);
    V11(i, i, i, i, i, i, i, i, i, i, i, x);
}
