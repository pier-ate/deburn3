// Native stand-ins for CGraphicsManager::Construct (0x3C8A0): RwRasterCreate 0x1DE870 (RenderWare, not LTCG) and
// _CIpow 0x244E9C (x87 st1 ^ st0, so the body only has to pop one).
static void (*volatile g_gcFp)();
static volatile int g_gcR;

extern "C" {
void *RwRasterCreate(int width, int height, int depth, int flags)
{
    g_gcR = width + height + depth + flags;
    g_gcFp();
    return (void *)g_gcR;
}

__declspec(naked) void _CIpow() { __asm { fmulp st(1), st(0) } __asm { ret } }
}
