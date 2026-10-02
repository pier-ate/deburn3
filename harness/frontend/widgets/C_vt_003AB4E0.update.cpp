// Stand-in for C_vt_003AB4E0::Update, in its own object so that it is not placed directly after
// slot 0 (the harness would read slot 0's tail jump as an internal branch).
#include "frontend/C_vt_003AB4E0.h"
#include "common/conv.h"
static void (*volatile g_clobBD850)();
static volatile int g_sinkBD850[4];
// 0xBD850 stand-in: this=EAX, dt on the stack, ret 4; calls out.
void C_vt_003AB4E0::Update(int dt)
{
    CONV_STACK(dt);
    g_sinkBD850[4] = (int)this;
    g_clobBD850();
    g_sinkBD850[5] = dt;
}
