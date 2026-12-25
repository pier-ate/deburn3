// w43b: stand-ins for 0x117870 (Mvp_PlayerCarUpdate_117870): the rumble tuning variables it reads (.data in the game,
// registered at run time: the escape array keeps them from being folded) and the wall gather 0x1AB820.
#define OWN_g_envSlotValue            // (b6x) config/inobject_keep.txt
#define OWN_g_fe_5A3759
#define OWN_g_hudShowIcon
#define OWN_g_modeA
#define OWN_g_modeB
#include "core/conv.h"
#include "common/pin.h"

int   g_rumbleKerbKerbJoltType0Samll1Large = 1;                        // 0x004A1CA0
float g_rumbleKerbKerbJoltTimeS = 0.15f;                               // 0x003C8440
int   g_rumbleBoostBoostJoltType0Samll1Large = 1;                      // 0x003C8414
float g_rumbleBoostBoostJoltAmount00To10 = 0.8f;                       // 0x003C8418
float g_rumbleBoostBoostJoltTimeS = 0.6f;                              // 0x003C841C
float g_rumbleBoostBoostFadeTimeS = 0.2f;                              // 0x003C8420
float g_rumbleBoostStartBoostStartAcceleratorRumble00To10 = 0.3f;      // 0x003C8424
float g_rumbleBoostStartBoostStartBrakesReleasedRumble00To10 = 0.38f;  // 0x003C8428
extern int g_rumble41A4E8, g_rumble7547C8;          // defined in src/vehicle/playercarrumble.cpp
extern float g_rumble41A4E0, g_rumble41A4E4, g_rumble41A4DC, g_rumble41A4D4, g_rumble41A4D8, g_rumble7547C4;
void *volatile harness_escape_rumbletune[] = {
    &g_rumbleKerbKerbJoltType0Samll1Large, &g_rumbleKerbKerbJoltTimeS, &g_rumbleBoostBoostJoltType0Samll1Large,
    &g_rumbleBoostBoostJoltAmount00To10, &g_rumbleBoostBoostJoltTimeS, &g_rumbleBoostBoostFadeTimeS,
    &g_rumbleBoostStartBoostStartAcceleratorRumble00To10, &g_rumbleBoostStartBoostStartBrakesReleasedRumble00To10,
    &g_rumble41A4E8, &g_rumble41A4E0, &g_rumble41A4E4, &g_rumble41A4DC, &g_rumble7547C8, &g_rumble41A4D4,
    &g_rumble41A4D8, &g_rumble7547C4 };

static int g_sGather;
static int (*volatile g_clobGather)(int) = 0;

// 0x1AB820 SDebugWallBuffer::GatherWalls: this=ECX, player pushed, ret 4.
struct SDebugWallBuffer { void GatherWalls(int player); };
void SDebugWallBuffer::GatherWalls(int player)
{
    CONV_STACK(player);
    g_sGather = (int)this + player;
    g_clobGather(0);
}
typedef void (SDebugWallBuffer::*PFN_Gather)(int);
PIN_METHOD(SDebugWallBuffer, GatherWalls, PFN_Gather);      // the game's caller: lea ecx,[esi+0x1590]; push slot
