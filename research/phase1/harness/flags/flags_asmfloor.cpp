// Flags case: a whole function of inline asm (floor via fist/fisub and the sign of the
// remainder), 0x1AF40. Float argument on the stack (the asm takes its address), result in
// XMM0. No EBP frame: under these flags VC 7.1 addresses asm locals off ESP.
// TARGET 0x0001af40 ?FloorF@@

// NOINL is empty normally. The flag matrix defines it as __declspec(noinline) for /Ob2 runs,
// so that the targets survive as functions.
#ifndef NOINL
#define NOINL
#endif

NOINL float FloorF(float x)
{
    int i;
    float rem;
    __asm {
        fld   x
        fist  i
        fisub i
        fstp  rem
        mov   eax, i
        mov   edx, rem
        add   edx, 0x7fffffff     // carry if rem < 0 (sign bit set, nonzero)
        sbb   eax, 0
        mov   i, eax
    }
    return (float)i;
}

float g_f[4];
int g_i;

extern "C" __declspec(dllexport) void HarnessEntry(float a)
{
    float t = (a - g_f[0]) * g_f[1];
    g_i = (int)FloorF(t);
    g_f[2] = g_f[3] - (float)g_i;
}
