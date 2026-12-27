// Stand-ins for the callees of CB3CrashNavPage::Prepare (0x74940) beyond screen_standins.h:
// the music player (shared with flow/noticechoice), the region/profile helpers and the picker widgets.
#include "../flow/noticechoice.music.cpp"
#include "frontend/widgetmgr.h"
#include "game/savegame.h"
#include "camera/tracktables.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"

static void (*volatile g_cbClob)();
static volatile int g_cbSink[16];

SProfileRecord *g_profile;              // 0x44CFBC
extern bool g_mapBackgroundPending;                       // 0x4A1D46

// 0x158920 (cdecl, region on the stack)
bool IsRegionAvailable(int region)
{
    g_cbSink[0] = region;
    g_cbClob();
    return g_cbSink[1] != 0;
}
// The game calls it from other units too, so it keeps cdecl (`push region`); pinned so LTCG doesn't
// give it a register argument from this unit's call sites alone.
PIN_FUNC(IsRegionAvailable);

// 0x1E3D0 (flag=EAX, record=EBX, region on the stack, ret 4)
bool __stdcall RegionHasNewEvent(bool flag, SProfileRecord *record, int region)
{
    CONV_STACK(region);
    // Three values live across the calls (as loadscreen's stand-in) so `record` is homed in EBX, the
    // game's register for it; with two it landed in EDI and pushed 0x74940's `this` into EBX.
    g_cbSink[2] = flag;
    int x = g_cbSink[3], y = g_cbSink[13];
    g_cbClob();
    ((int *)record)[0] = region + x + y;
    g_cbClob();
    g_cbSink[3] = x + 1; g_cbSink[13] = y + 2; g_cbSink[4] = x * y;
    return ((int *)record)[1] != 0;
}

// 0xC5B20 CB3GlobeComponent::Prepare (this=EBX, sel on the stack, ret 4)
bool CB3GlobeComponent::Prepare(int sel)
{
    CONV_STACK(sel);
    ALIGN_NEED();
    g_cbClob();
    g_cbSink[5] = sel;
    int *p = (int *)g_cbSink;
    for (int n = g_cbSink[9]; n; n--, p++) {
        g_cbClob();
        *p = n;
    }
    g_cbSink[6] = (int)this;
    g_cbSink[10] = (int)this;
    return true;
}

// 0xD8530 CB3SatNavComponent::Prepare (this=EBX, three stack arguments, ret 0xC)
bool CB3SatNavComponent::Prepare(int kind, int sel, int b)
{
    CONV_STACK(kind);
    CONV_STACK(sel);
    CONV_STACK(b);
    ALIGN_NEED();
    g_cbClob();
    g_cbSink[7] = kind + sel + b;
    int *p = (int *)g_cbSink;
    for (int n = g_cbSink[11]; n; n--, p++) {
        g_cbClob();
        *p = n;
    }
    g_cbSink[8] = (int)this;
    g_cbSink[12] = (int)this;
    return true;                        // the game's body ends with `mov al,1`
}
