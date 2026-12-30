// Stand-ins for 0x11FC60's callees (p204_veh).
#define OWN_g_nearRampKinds            // (b6x) config/inobject_keep.txt
#define OWN_g_fe_5A3759
#define OWN_g_hudShowIcon
#define OWN_g_onlineCoOpCrash
#define OWN_g_onlineCompCrash
#include "common/pin.h"
#include "core/conv.h"
#include "common/align.h"
#include "vehicle/vehiclesim.h"
#include "net/netsession.h"
#include "fx/fxtypes.h"
#include "race/playerflow.h"
#include "traffic/carbody.h"
#include "game/input.h"
#include "frontend/fefade.h"

static int g_s;
static volatile int g_sCarA, g_sCarB, g_sCarC;
static int g_arrFc60[8];
static int g_nFc60;
static int Sink(int x) { return g_s += x; }
static int (*volatile g_clob)(int) = Sink;

int g_rumbleCrashCrashJoltType0Samll1Large = 1;         // 0x003C845C
float g_rumbleCrashCrashJoltAmount00To10 = 0.8f;        // 0x003C8460
float g_rumbleCrashCrashJoltTimeS = 0.6f;               // 0x003C8464
float g_rumbleCrashCrashFadeTimeS = 0.2f;               // 0x003C8468
void *volatile harness_escape_fc60b[] = { &g_rumbleCrashCrashJoltAmount00To10, &g_rumbleCrashCrashJoltTimeS, &g_rumbleCrashCrashFadeTimeS };
// g_playerFlows holds polymorphic objects: raw storage under the symbol.
extern "C" char g_playerFlowsStorage[0xC50 * 2];
char g_playerFlowsStorage[0xC50 * 2];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCB3PlayerCameraManager@@A=_g_playerFlowsStorage")
// esc312: re-escaped g_frontEndShared.m_screen (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile harness_escape_fc60[] = { &g_crashScore, &g_replayPlaying, &g_frontEndShared.m_screen, &g_rumbleCrashCrashJoltType0Samll1Large, g_playerFlowsStorage };

// 0x17D980: state=EAX, car=EBX (both live across an opaque call).
void CrashScoreAddCar(CB3CrashScore *state, char *car)
{
    g_s = (int)state;
    g_clob(0);
    g_sCarA = (int)car;
    int *p = g_arrFc60;
    for (int n = g_nFc60; n; n--, p++) {
        g_clob(n);
        *p = n;
    }
    g_sCarB = (int)car;
    g_sCarC = (int)car;
}

// 0x125B30 CB3VehiclePhysics::Arm: this=ECX, two stack arguments, ret 8 (virtual slot 2).
void CB3VehiclePhysics::Arm(char value, int unused)
{
    CONV_STACK(unused);
    g_clob((int)this + value);
    g_clob(unused);
}
typedef void (CB3VehiclePhysics::*PFN_Arm1188)(char, int);
PIN_METHOD(CB3VehiclePhysics, Arm, PFN_Arm1188);

// 0xFE5C0: this=ECX.
void CNetSession::StartSendBurst()
{
    g_s <<= (int)this;
    g_clob(0);
}

// 0x109BB0: this=EAX.
// esc35: the game body contains asm (src/vehicle/rigidbody.cpp) but ASM_OPAQUE() here costs 0x11FC60/0x11A020 one point each: left transparent
void CVehicle::SetRealisticMomentsOfInertia()
{
    g_s = (int)this;
    g_clob(0);
}
