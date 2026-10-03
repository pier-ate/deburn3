// Stand-ins for vehicle_001 callees: CRT strstr (cdecl, pinned) and CVehicleTuning::Unregister.
#include <string.h>
#include "common/pin.h"
#include "physics/vehicletuning.h"

static int g_s;
static int Sink(int x) { return g_s += x; }
static int (*volatile g_clob)(int) = Sink;

extern "C" char *__cdecl strstr(const char *a, const char *b)
{
    return (char *)g_clob((int)a + (int)b[0]);
}
PIN_FUNC(strstr);

#include "unregister_standin.inc"
