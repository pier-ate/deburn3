// Stand-ins for src/physics/vehiclephysics.cpp (CVehicleStats::Register callees).
#include "physics/vehicletuning.h"
#include "core/valuedb.h"
#include "cg1/cgsid.h"
#include "common/conv.h"

static void (*volatile g_fp)();
static int volatile g_sink, g_sink2, g_sink3;
static float volatile g_fsink;

// 0x1AEE20 RegisterFloat: flags=EAX, group=ECX, name=EDX, the rest on the stack (ret 0x18).
void CValueRegistry::RegisterFloat(const char *name, const char *group, float *var, const char *cfg,
                                   float min, float max, unsigned char count, int flags)
{
    CONV_STACK_THIS();
    CONV_STACK(var);
    CONV_STACK(cfg);
    CONV_STACK(min);
    CONV_STACK(max);
    CONV_STACK(count);
    g_sink = flags;
    g_sink2 = (int)group;
    g_sink3 = (int)name;
    g_fp();
    g_sink = (int)var + (int)cfg + count;
    g_fsink = min + max;
}
