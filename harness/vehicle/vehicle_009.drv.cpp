// Harness driver for src/vehicle/vehicle_009.cpp. The only caller is 0x1AE4D7:
// push ebx (player); lea esi,[edi+0x1265C0]; call 0x18BF70.
#include "vehicle/vehiclemodelset.h"
#include "core/vec4.h"
#include "game/racers.h"
#include "../score/replay.standins.h"
#include "common/conv.h"
#include "common/pin.h"

CRaceObj   g_race;
CRaceState g_raceState;
static void (*volatile g_fp)();
static volatile int g_sink;

// 0x19AAC0: standard thiscall (ret 8).
void CModelLight::SetColour(int material, const CVec4 *colour)
{
    g_sink = material;
    g_sink = (int)colour;
    g_fp();
}
typedef void (CModelLight::*PFN_SetColour)(int, const CVec4 *);
PIN_METHOD(CModelLight, SetColour, PFN_SetColour);

static volatile int g_cnt;
// 0x17CBB0: this=EBX, player on the stack, ret 4 (loops keep ESI/EDI busy).
static char *volatile g_ptr;
void CModelFx1::Update(int player)
{
    CONV_STACK(player);
    if (pad[8])
        return;
    if (!*(int *)pad)
        return;
    char *p = g_ptr;
    for (int n = 6; n; n--) {
        g_fp();
        g_ptr = p;
        p += 0x20;
    }
    g_sink = pad[1];
    g_fp();
    g_sink = pad[2] + player;
}

// 0x17D1F0: this=EDI, arg on the stack, ret 4.
void CModelFx2::Update(int arg)
{
    CONV_STACK(arg);
    for (int i = g_cnt; i; i--)
        g_fp();
    g_sink = pad[0] + arg;
    g_fp();
    g_sink = pad[1];
}

extern "C" __declspec(dllexport) void HarnessEntry(char *base, int player)
{
    g_fp();
    CVehicleModelSet *set = (CVehicleModelSet *)(base + 0x1265C0);
    set->UpdateLights(player);
    g_sink = (int)base;
    g_fp();
}
