// p301_vehi stand-ins for 0x117F90 (CVehicle::Func_117F90): callees living in other TUs.
#define OWN_g_envSlotValue            // (b6x) config/inobject_keep.txt
#define OWN_g_fe_5A3759
#define OWN_g_hudShowIcon
#define OWN_g_modeA
#define OWN_g_modeB
#include "common/pin.h"
#include "core/conv.h"
#include "common/align.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/playercar.h"
#include "vehicle/carcontrols.h"
#include "vehicle/netsnapshot.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "gamemodes/modes007.h"
#include "render/graphicsmgr.h"

#include "../../src/app/app_003.cpp"        // CPad::Accelerate/Brake/SteerX (matching)
#include "../../src/app/app_005.cpp"        // CPad::Button14/17/18
#include "../../src/app/app_006.cpp"        // CPad::Button16 (out-of-line copy)
#include "../../src/score/score_002.cpp"    // CBoostBar::TryStart

static void (*volatile g_fp301)();
static volatile int g_s301, g_s301b;
CGraphicsManager g_graphicsManager;         // 0x004D6170
void *volatile harness_escape_p301[] = { &g_graphicsManager, &g_snapshot };

// 0x104D30: this=ECX, tail-called. (0x11ECF0 is real source since p517.)
void CPlayerCar::Func_104D30()
{
    g_s301b = (int)this;
    g_fp301();
}
// 0x18FFB0: this=EAX, two stack arguments, ret 8.
bool CCarControls::Receive(CSnapshotBuffer *snap, bool full)
{
    CONV_STACK(snap);
    CONV_STACK(full);
    buttons = (unsigned char)g_s301;
    shift = (float)g_s301;
    steer = (float)g_s301b;
    pedal = (float)g_s301b;
    g_fp301();
    return g_s301 != 0;
}
// 0x198210: this=EAX, one stack argument, ret 4.
bool CRaceProgress::TimeSinceMarkC(float margin)
{
    CONV_STACK(margin);
    // esc372: a read-only body like the game's (racer+0x1410 mark vs +0x10DC time) was neutral for 0x117F90 (14).
    g_s301 = (int)this;
    g_fp301();
    return g_s301b != 0;
}
// 0x10DCA0: two zeros in EDI/ESI, three stack arguments, ret 0xC.
void __stdcall Func_10DCA0(void *table, CSlotCar *car, int slot, int zeroB, int zeroA)
{
    CONV_STACK(table); CONV_STACK(car); CONV_STACK(slot);
    g_fp301();
    g_s301 = zeroA;
    g_s301b = zeroB;
    g_fp301();
    g_s301b += zeroA;
    g_s301 += zeroB;
}
// 0x125100: this=ESI, three stack arguments, ret 0xC.
void CSlotCar::Func_125100(int a, float b, void *c)
{
    CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    g_fp301();
    g_s301 = (int)this;
    g_fp301();
    g_s301b = (int)this;
}
float g_minBoostTime = 1.0f;                // 0x003F72DC
float g_minBoostRecoveryTime = 0.5f;        // 0x003F72E0
float g_boostBarSizes[4] = { 240.0f, 360.0f, 600.0f, 720.0f };  // 0x003F72E4
typedef void (CPlayerCar::*PFN_pcv)();
// 0x11ECF0 needs no pin: CCarSlot9Base's own virtual Slot9 (esc680).
PIN_METHOD(CPlayerCar, Func_104D30, PFN_pcv);
