// Stand-ins for the callees of C_vt_003AC0D8::Func_74940 (0x74940) beyond screen_standins.h:
// the music player (shared with flow_013), the region/profile helpers and the picker widgets.
#include "../flow/flow_013.music.cpp"
#include "frontend/widgetmgr.h"
#include "game/savegame.h"
#include "camera/tracktables.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"

static void (*volatile g_cbClob)();
static volatile int g_cbSink[16];

SProfileRecord *g_profile;              // 0x44CFBC
bool g_fe_4A1D46;                       // 0x4A1D46

// 0x158920 (cdecl, region on the stack)
bool IsRegionAvailable(int region)
{
    g_cbSink[0] = region;
    g_cbClob();
    return g_cbSink[1] != 0;
}

// 0x1E3D0 (flag=EAX, record=EBX, region on the stack, ret 4)
bool __stdcall Func_1E3D0(bool flag, SProfileRecord *record, int region)
{
    CONV_STACK(region);
    g_cbSink[2] = flag;
    int x = g_cbSink[3];
    g_cbClob();
    ((int *)record)[0] = region + x;
    g_cbClob();
    g_cbSink[4] = x * 3;
    return ((int *)record)[1] != 0;
}

// 0xC5B20 CB3GlobeComponent::Func_C5B20 (this=EBX, sel on the stack, ret 4)
bool CB3GlobeComponent::Func_C5B20(int sel)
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

// 0xD8530 CB3SatNavComponent::Func_D8530 (this=EBX, three stack arguments, ret 0xC)
bool CB3SatNavComponent::Func_D8530(int kind, int sel, int b)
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
