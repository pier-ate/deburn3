// `vector constructor iterator' (??_H, 0x11000) keeps the standard stdcall convention in the game (it has
// non-LTCG callers): ptr, size, count, ctor all pushed, ret 0x10. A native (non-/GL) caller gives the
// harness the same; without it LTCG passed count/ptr in EAX/ECX (ret 8) to CParticleType::DrawList 0x34130's
// call (esc470; the lensflare.vctor.nogl.cpp pattern, match_m13).
#pragma inline_depth(0)
struct SVctorPin007 { int a; SVctorPin007() { a = 0; } };
extern "C" void *volatile g_vctorPinSink007;
void *volatile g_vctorPinSink007;
extern "C" void VctorPin007()
{
    SVctorPin007 p[3];
    g_vctorPinSink007 = p;
}
