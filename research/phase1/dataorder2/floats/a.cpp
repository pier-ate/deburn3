// floats/a. Source order of literals: 100.0f, 1.5f, 3.0f, 0.5f (shared with b, c, main), 0.1 (double).
// __real names: 100=42c80000 1.5=3fc00000 3=40400000 0.5=3f000000 0.1=3fb999999999999a
__declspec(noinline) float a_f(float x) { return x * 100.0f + 1.5f; }
__declspec(noinline) float a_g(float x) { return x * 3.0f - 0.5f; }
__declspec(noinline) double a_d(double x) { return x * 0.1; }
