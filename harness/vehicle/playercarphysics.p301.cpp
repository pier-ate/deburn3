// p301_vehi stand-ins for 0x117F90 (CVehicle::GetDrivingControls): callees living in other TUs.
#define OWN_g_nearRampKinds            // (b6x) config/inobject_keep.txt
#define OWN_g_fe_5A3759
#define OWN_g_hudShowIcon
#define OWN_g_onlineCoOpCrash
#define OWN_g_onlineCompCrash
#include "common/pin.h"
#include "core/conv.h"
#include "common/align.h"
#include "vehicle/vehiclesim.h"
#include "vehicle/playercar.h"
#include "vehicle/carcontrols.h"
#include "vehicle/snapshotbuffer.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "gamemodes/offlinemodes.h"
#include "render/graphicsmgr.h"

#include "../../src/app/paddriving.cpp"     // CPad::Accelerate/Brake/SteerX (matching)
#include "../../src/app/padbuttons.cpp"     // CPad::LeftThumbButton/17/18
#include "../../src/app/padcombo.cpp"       // CPad::ButtonA (out-of-line copy)
#include "../../src/score/boostbar.cpp"    // CBoostBar::TryStart

static void (*volatile g_fp301)();
static volatile int g_s301, g_s301b;
CGraphicsManager g_graphicsManager;         // 0x004D6170
void *volatile harness_escape_p301[] = { &g_graphicsManager, &g_snapshot };

// 0x104D30: this=ECX, tail-called. (0x11ECF0 is real source since p517.)
#include "vehicle/cartables.h"          // q30x: CAICarSlots
void CAICarSlots::Controls()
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
    brake = (float)g_s301;
    steer = (float)g_s301b;
    pedal = (float)g_s301b;
    g_fp301();
    return g_s301 != 0;
}
// 0x198210: this=EAX, one stack argument, ret 4.
bool CRaceProgress::ResetWithin(float margin)
{
    CONV_STACK(margin);
    // esc372: a read-only body like the game's (racer+0x1410 mark vs +0x10DC time) was neutral for 0x117F90 (14).
    g_s301 = (int)this;
    g_fp301();
    return g_s301b != 0;
}
// 0x10DCA0: two zeros in EDI/ESI, three stack arguments, ret 0xC.
void __stdcall StartCrashOfRaceCar(CB3CrashActionDirector *table, CSlotCar *car, int slot, const CSlotContact *pair, const CRaceResult *info)
{
    int contactPair = (int)pair, crashInfo = (int)info;
    CONV_STACK(table); CONV_STACK(car); CONV_STACK(slot);
    g_fp301();
    g_s301 = crashInfo;
    g_s301b = contactPair;
    g_fp301();
    g_s301b += crashInfo;
    g_s301 += contactPair;
}
// 0x125100: this=ESI, three stack arguments, ret 0xC.
void CSlotCar::FireAirRamWithDirection(int a, float b, void *c)
{
    CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    g_fp301();
    g_s301 = (int)this;
    g_fp301();
    g_s301b = (int)this;
}
extern float g_minBoostTime;
extern float g_minBoostRecoveryTime;
extern float g_boostBarSizes[4];
typedef void (CAICarSlots::*PFN_pcv)();
// 0x11ECF0 needs no pin: CCarSlot9Base's own virtual Slot9 (esc680).
PIN_METHOD(CAICarSlots, Controls, PFN_pcv);
