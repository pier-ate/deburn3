// `vector constructor iterator' (??_H, 0x11000) keeps the standard stdcall convention in the game (non-LTCG
// callers exist): ptr, size, count, ctor all pushed, ret 0x10. A native (non-/GL) caller gives the harness the
// same (copy of harness/render/render_006.vctor.nogl.cpp; CBootTask::Render 0x134D0 builds its 20 arrows with it).
#pragma inline_depth(0)
struct SVctorPin { int a; SVctorPin() { a = 0; } };
extern "C" void *volatile g_vctorPinSink;
void *volatile g_vctorPinSink;
extern "C" void VctorPin()
{
    SVctorPin p[3];
    g_vctorPinSink = p;
}
