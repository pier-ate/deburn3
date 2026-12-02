// tools/x86approx/f2i.c (wb4): what the native port's compiler (VS 2022 x86, /arch:AVX) makes of out-of-range
// float -> integer conversions, which C leaves undefined and clang for WebAssembly saturates (or treats as poison).
#include <stdio.h>

static volatile float g_in[] = {-31.0f, -1.0f, -0.5f, -200.0f, 255.0f, 256.0f, 300.0f, 65535.0f, 65536.0f, 70000.0f,
                                2147483520.0f, 2147483648.0f, 3e9f, 4294967040.0f, 4294967296.0f, 1e10f, -3e9f,
                                -2147483648.0f, -1e10f};

int main(void)
{
    for (unsigned i = 0; i < sizeof g_in / sizeof g_in[0]; i++) {
        float f = g_in[i];
        printf("%14.1f: uchar %3u schar %4d ushort %5u short %6d uint %10u int %11d\n", f, (unsigned char)f,
               (signed char)f, (unsigned short)f, (short)f, (unsigned)f, (int)f);
    }
    return 0;
}
