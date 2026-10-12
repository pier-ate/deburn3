// esc50_slots lab1: slot order of address-taken locals (VC7.1 /O2 /GL).
// Run: bash build/agent_esc50_slots/h.sh research/esc50_slots/lab1.cpp --dump Lab   (flags /O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL)
// Each probe returns a distinct constant so the linker does not fold them.
__declspec(noinline) void Take(int *p) { *p = 1; }
__declspec(noinline) void TakeF(float *p) { *p = 1.0f; }
__declspec(noinline) void TakeD(double *p) { *p = 1.0; }
__declspec(noinline) int Get() { return 3; }

// A: declared a,b,c; addresses taken a,b,c
__declspec(noinline) int LabA() { int a, b, c; Take(&a); Take(&b); Take(&c); return a + b * 2 + c * 3 + 1; }
// B: declared a,b,c; addresses taken c,b,a
__declspec(noinline) int LabB() { int a, b, c; Take(&c); Take(&b); Take(&a); return a + b * 2 + c * 3 + 2; }
// C: declared a,b,c; taken a,b,c; read back c,b,a (last-use order reversed)
__declspec(noinline) int LabC() { int a, b, c; Take(&a); Take(&b); Take(&c); int r = c * 3; r += b * 2; r += a; return r + 3; }
// D: different live lengths: a used last at end, b dies early
__declspec(noinline) int LabD() { int a, b, c; Take(&a); Take(&b); int t = b; Take(&c); return a + t * 2 + c * 3 + 4; }
// E: sizes: char, double, int
__declspec(noinline) int LabE() { char a[3]; double d; int i; Take((int *)a); TakeD(&d); Take(&i); return a[0] + (int)d + i + 5; }
// F: float then int then float
__declspec(noinline) int LabF() { float x; int i; float y; TakeF(&x); Take(&i); TakeF(&y); return (int)(x + y) + i + 6; }
// G: number of uses: a used 1x, b used 4x, c 2x
__declspec(noinline) int LabG() { int a, b, c; Take(&a); Take(&b); Take(&c); return a + b * b * b * b + c * c + 7; }
// H: nested block local vs function-scope
__declspec(noinline) int LabH() { int a; Take(&a); int r; { int b; Take(&b); r = b; } int c; Take(&c); return a + r + c + 8; }
// I: declared c,b,a (reverse), taken a,b,c
__declspec(noinline) int LabI() { int c, b, a; Take(&a); Take(&b); Take(&c); return a + b * 2 + c * 3 + 9; }

extern "C" __declspec(dllexport) int HarnessEntry()
{
    return LabA() + LabB() + LabC() + LabD() + LabE() + LabF() + LabG() + LabH() + LabI() + Get();
}
