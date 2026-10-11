// Non-/GL stand-ins for src/frontend/widgets/C_vt_003AB530.cpp (Func_C5B20, 0xC5B20): the CRT's sprintf (0x243215) and
// the read-only id tables, whose values the compiler must not see.
#include "assets/events.h"
#include "assets/vehicledb.h"
#include "hud/hudwidget.h"

HudDrawFn g_hudFontTextDraw;            // 0x3A7B88

static void (*volatile g_spFp)();
static const void *volatile g_spEscape;
extern "C" int __cdecl sprintf(char *buf, const char *fmt, ...)
{
    double align_need_ = 0.0; (void)align_need_;
    g_spEscape = buf;
    g_spEscape = fmt;
    g_spFp();
    buf[0] = 0;
    return 0;
}

extern const CgsID g_events[kNumEvents];
const CgsID g_events[kNumEvents] = { 1 };
extern const CgsID g_trackVariants[kNumTrackVariants];
const CgsID g_trackVariants[kNumTrackVariants] = { 2 };
extern const CgsID *const g_eventGroups[kNumEventGroups];
const CgsID *const g_eventGroups[kNumEventGroups] = { g_events, g_events, g_events, g_events, g_events, g_events, g_events };
extern const CgsID g_vehicleIds[kNumVehicleIds];
const CgsID g_vehicleIds[kNumVehicleIds] = { 3 };
