// Stand-in for CTrafficDriver::Remove (0x1A75A0, this=ECX; recursive through m_trailer): clobbers everything.
#include "traffic/trafficcar.h"
static void (*volatile g_fpRemove)();
volatile int g_sinkRemove;
void CTrafficDriver::Remove()
{
    g_sinkRemove = (int)this;
    g_fpRemove();
}
