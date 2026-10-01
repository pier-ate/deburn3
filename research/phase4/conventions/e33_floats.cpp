// E33: can a second/third float param get XMM1/XMM2?
volatile float g0, g1, g2;
__declspec(noinline) float A(float a, float b) { return a * a + b * b; }
__declspec(noinline) float B(float a, float b, float c) { return (a * a + b * b) * (c * c); }
__declspec(noinline) float C(float a, float b) { float t = b * b; return a * a + t * t; }
__declspec(noinline) void D(float a, float b) { g0 = a * b; g1 = b * a + b; g2 = a + b * a; }
__declspec(noinline) float E(int i, float a, float b) { return a * a + b * b + (float)i; }
extern "C" __declspec(dllexport) void HarnessEntry(float x, float y, float z)
{
    g0 = A(x, y); g1 = B(x, y, z); g2 = C(x, y); D(x, y); g0 = E(3, x, y);
}
