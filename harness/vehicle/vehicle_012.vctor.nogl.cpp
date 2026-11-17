// `vector constructor iterator' (??_H, 0x11000) keeps the standard stdcall convention in the game (it has
// non-LTCG callers): ptr, size, count, ctor all pushed, ret 0x10. A native (non-/GL) caller gives the
// harness the same; without it LTCG passed count/ptr in EAX/ECX (ret 8) to DrawTagSprite 0x18F060's call
// (w9b; the render_007.vctor.nogl.cpp pattern, esc470).
#pragma inline_depth(0)
struct SVctorPin012 { int a; SVctorPin012() { a = 0; } };
extern "C" void *volatile g_vctorPinSink012;
void *volatile g_vctorPinSink012;
extern "C" void VctorPin012()
{
    SVctorPin012 p[3];
    g_vctorPinSink012 = p;
}
