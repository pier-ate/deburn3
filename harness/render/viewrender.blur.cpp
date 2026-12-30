// Stand-in for SpeedBlurPassA 0x41480 (src/render/viewrender.cpp): the RwXb draw. (h1f: the shader-constant setter is the
// real d3d8ltcg.lib's.)
static void (*volatile g_blurFp)();
static volatile int g_blurSink;
static const void *volatile g_blurEscape;

// 0x1D7D50 RwXbDrawWithState (cdecl): the vertex block escapes.
extern "C" void RwXbDrawWithState(int mode, int count, int verts, int stride)
{
    g_blurEscape = (const void *)verts;
    g_blurSink = mode + count + stride;
    g_blurFp();
}
// esc431: the game pushes all four (cdecl); ours had mode/count in EAX/ECX. The address keeps it cdecl.
void *volatile g_pinRwXbDraw = (void *)&RwXbDrawWithState;      // 0x41EC0 914 -> 877
