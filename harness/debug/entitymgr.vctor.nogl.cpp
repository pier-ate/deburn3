// `vector constructor iterator' (??_H, 0x11000) keeps the standard stdcall convention in the game (it has
// non-LTCG callers); a native (non-/GL) caller gives the harness the same (recipe: render_006.vctor.nogl.cpp).
#pragma inline_depth(0)
struct SVctorPinEnt { int a; SVctorPinEnt() { a = 0; } };
extern "C" void *volatile g_vctorPinSinkEnt;
void *volatile g_vctorPinSinkEnt;
extern "C" void VctorPinEnt()
{
    SVctorPinEnt p[3];
    g_vctorPinSinkEnt = p;
}
