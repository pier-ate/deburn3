// Stand-in for FindCrashEventIndex (0x157720; `inline` in assets_008.cpp, called out of line here):
// cdecl, the id on the stack, a search loop.
#include "assets/progressiondata.h"
static volatile int g_vdbSink[64];
int FindCrashEventIndex(CgsID id)
{
    for (int i = 0; i < g_vdbSink[0]; i++)
        if (((volatile CgsID *)g_vdbSink)[i] == id)
            return i;
    return -1;
}
