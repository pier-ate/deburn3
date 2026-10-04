// CVec4::NormaliseLength (0x2C0D0) stand-in: this=EAX, length in XMM0. The original's cross-module call
// clobbers every XMM register (the caller spills its live vectors), so this one calls through g_fp.
#include "core/vec4.h"
#include "common/align.h"
static void (*volatile g_fpv)();
static volatile float g_lenSink;
float CVec4::NormaliseLength()
{
    ALIGN_NEED();
    v = _mm_mul_ps(v, v);
    g_fpv();
    return g_lenSink;
}
