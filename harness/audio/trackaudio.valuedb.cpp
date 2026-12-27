// Stand-in for CValueRegistry::RegisterFloat (0x1AEE20) used by src/audio/trackaudio.cpp's targets.
#include "common/conv.h"
#include "core/valuedb.h"

static void (*volatile g_vdFp)();
static volatile int g_vdSink;
static void *volatile g_vdEscape;

// flags=EAX, group=ECX, name=EDX, the rest on the stack (ret 0x18).
void CValueRegistry::RegisterFloat(const char *name, const char *group, float *var, const char *cfg,
                                   float min, float max, unsigned char count, int flags)
{
    CONV_STACK_THIS();
    CONV_STACK(var);
    CONV_STACK(cfg);
    CONV_STACK(min);
    CONV_STACK(max);
    CONV_STACK(count);
    g_vdSink = flags;
    g_vdEscape = (void *)group;
    g_vdEscape = (void *)name;
    g_vdFp();
    g_vdEscape = this;
    g_vdEscape = var;
    g_vdEscape = (void *)cfg;
    g_vdSink = (int)min + (int)max + count;
}
