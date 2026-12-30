// `vector constructor iterator' (??_H, 0x11000) has non-LTCG callers in the game (RW/CRT code from
// 0x24E206 on), so it keeps the standard stdcall convention: ptr, size, count, ctor all pushed, ret 0x10.
// A native (non-/GL) caller here gives the harness the same: without it LTCG passes count in EAX and
// ptr in ECX (TestSunSeen 0x33130, match_m13).
#pragma inline_depth(0)
struct SVctorPin { int a; SVctorPin() { a = 0; } };
extern "C" void *volatile g_vctorPinSink;
void *volatile g_vctorPinSink;
extern "C" void VctorPin()
{
    SVctorPin p[3];
    g_vctorPinSink = p;
}
