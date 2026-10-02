// Harness driver for src/render/shadow.cpp (run with shadow.rw.cpp).
// 0x13A9A etc.: plain calls with nothing live.
unsigned char g_shadowFlag;             // 0x004A1D29
void ResetAlphaBlend();
static void (*volatile g_fp)();

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_fp();
    ResetAlphaBlend();
    g_fp();
}
