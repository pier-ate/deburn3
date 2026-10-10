// CVec4::NormaliseLength (0x2C0D0): this in EAX, length in XMM0. InitalisePosition (0x1A7600) reloads its
// constants after every call, so the stand-in clobbers every register (a real body leaves XMM4+ intact).
#include "core/vec4.h"

static void (*volatile g_nlFp)();
static CVec4 *volatile g_nlAligned;
static volatile int g_nlSink;

__declspec(noinline) float CVec4::NormaliseLength()
{
    CVec4 d;
    g_nlAligned = &d;
    g_nlSink = (int)this;
    float r = x;
    g_nlFp();
    return r;
}
