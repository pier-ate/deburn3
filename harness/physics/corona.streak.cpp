// Stand-in for CStreak::AddSegment (0x35C00): this=EAX, pos=EDX, nine more stack dwords, ret 0x24; realigns the stack.
#include "physics/corona.h"
#include "render/trails.h"
#include "common/conv.h"
#include "common/align.h"
static void (*volatile g_fpStreak)();
static volatile int g_ss1, g_ss2;
bool CStreak::AddSegment(const CVec4 &pos, const CVec4 &colour, float time, float inner, float width,
                         float u, float v, float alpha, bool force, bool second)
{
    CONV_STACK(colour); CONV_STACK(time); CONV_STACK(inner); CONV_STACK(width); CONV_STACK(u); CONV_STACK(v);
    CONV_STACK(alpha); CONV_STACK(force); CONV_STACK(second);
    ALIGN_NEED();
    g_ss1 = (int)this + (int)&pos + (int)&colour + force + second;
    g_fpStreak();
    g_ss2 = (int)(time + inner + width + u + v + alpha);
    return g_ss1 != 0;
}
