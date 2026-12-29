// RwXbDrawWithState (0x1D7D50, RenderWare, plain cdecl) compiled without /GL like the game's copy:
// an opaque callee for CParticleType::DrawList (src/render/streaks.cpp).
static void (*volatile g_streakDrawHook)();
static volatile int g_streakDrawSink;
extern "C" void RwXbDrawWithState(int mode, int count, int vertices, int stride)
{
    g_streakDrawSink = mode + count + vertices + stride;
    g_streakDrawHook();
}
