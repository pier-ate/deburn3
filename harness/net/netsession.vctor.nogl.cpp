// `vector constructor iterator' (??_H, 0x11000) has non-LTCG callers in the game, so it keeps the standard
// stdcall convention (all four arguments pushed, ret 0x10). A native (non-/GL) caller gives the harness
// the same (same recipe as render_006.vctor.nogl.cpp). Used by CNetSession::Func_FC3D0 (0xFC3D0).
#pragma inline_depth(0)
struct SVctorPin { int a; SVctorPin() { a = 0; } };
extern "C" void *volatile g_vctorPinSink;
void *volatile g_vctorPinSink;
extern "C" void VctorPin()
{
    SVctorPin p[3];
    g_vctorPinSink = p;
}
