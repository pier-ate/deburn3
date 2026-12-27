// CRT stand-ins for render/zoomblur (compiled without /GL, so callers assume they clobber everything).
// 0x244E9C is the jump to _CIpow (x87 st1 ^ st0); the real one is x87 library code, so the stand-in
// only has to be an opaque non-LTCG function.
#include "../ai/aiavoidance.ftol2.nogl.cpp"

static volatile int g_powSink;
extern "C" void _CIpow()
{
    g_powSink = 1;
}
