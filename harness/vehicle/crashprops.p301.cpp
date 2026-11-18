// p301_vehi stand-ins for 0x10CD10 (Func_10CD10).
#include "common/pin.h"
#include "core/conv.h"
#include "core/vec4.h"
#include "core/random.h"
#include "core/hconst/h1.h"
#include "fx/fxtypes.h"
#include "game/racers.h"
#include "audio/sound3d.h"

static void (*volatile g_fp301)();
static volatile int g_s301;
static volatile float g_f301;
CRaceState g_raceState;                     // 0x0073A184
CRacerSlotRec g_slotCars[8];                // 0x0064B380
void *volatile harness_escape_p301[] = { &g_raceState, g_slotCars };
// 0x12B390: one stack argument, ret 4.
void __stdcall Func_12B390(void *record)
{
    CONV_STACK(record);
    g_s301 = (int)record;
    g_fp301();
}
// 0xFF160: a=EAX, b=ECX, result XMM0.
// AngleBetween: the real header inline (core/anglebetween.h, an out-of-line COMDAT; esc229; ClampedDotR is in p187).
// 0x48760: this=EAX, x87 result. The unsigned->float conversion keeps the result in ST0 as in the game
// (callers then stay on x87: 0x10D490 408 -> 350); returning a float global gave an XMM0 return (esc180).
// Calling Int() here instead loses 0x10D1C0.
extern inline __declspec(noinline) float CRandom::Float()
{
    return (float)Int() * kRandScale;
}
