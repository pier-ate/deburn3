// Harness driver for src/vehicle/vehiclemodel.cpp. Call sites shaped like the originals.
#include "common/pin.h"
#include "core/conv.h"
#include "ai/aidriver.h"
#include "camera/cartables.h"
#include "game/racers.h"
#include "hud/hudplayer_min.h"
#include "race/playerflow.h"
#include "vehicle/vehiclemodel.h"

static void (*volatile g_fp)();
volatile int g_sink;
bool g_752D80;                          // 0x00752D80
CRaceState g_raceState;                 // 0x0073A184
CHud g_hud;                             // 0x0054F900
extern "C" char g_playerFlowsStorage[0xC50 * 2];
char g_playerFlowsStorage[0xC50 * 2];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCPlayerFlow@@A=_g_playerFlowsStorage")
extern const int g_vehicleCategory[0x43];
const int g_vehicleCategory[0x43] = { 1, 2, 3, 4, 5, 6 };   // 0x0039FEA8

extern const CgsID g_trafficIds[NUM_TRAFFIC_IDS];
// 0x158A60 (camera_005), cdecl.
int FindCarIndex(CgsID id)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_trafficIds[i] == id)
            return i;
    }
    return -1;
}
const CgsID g_trafficIds[NUM_TRAFFIC_IDS] = { 0x5B55839B95EB4000ui64, 0x5B55839B96125000ui64 };

// 0x53D20: state=EAX, this=EDI.
void CHudPlayer::SetState(int s)
{
    g_sink = s;
    __asm xor esi, esi
    g_fp();
    *(int *)(pad + 4) = g_sink;
    *(int *)(pad + 8) = g_sink;
    g_fp();
    *(int *)(pad + 0xC) = *(int *)(pad + 4);
}

// Virtual slots that are not under test (vtables must stay alive).
void C_vt_003B11A0::Slot0() { g_fp(); }
void C_vt_003B11A0::Slot1() { g_fp(); g_sink = 1; }
void C_vt_003B11A0::Slot4() { g_fp(); g_sink = 4; }
void C_vt_003B11A0::Slot7() { g_fp(); g_sink = 7; }
void C_vt_003B11A0::Slot8(int a) { CONV_STACK(a); g_fp(); g_sink = a + 8; }
void C_vt_003B1204::Slot0() { g_fp(); }
void C_vt_003B1204::Slot1() { g_fp(); g_sink = 1; }
void C_vt_003B1204::Slot2() { g_fp(); g_sink = 2; }
void C_vt_003B1204::Slot4() { g_fp(); g_sink = 4; }
void C_vt_003B1204::Slot6() { g_fp(); g_sink = 6; }
void C_vt_003B1204::Slot7() { g_fp(); g_sink = 7; }
void C_vt_003B1204::Slot8(int a) { CONV_STACK(a); g_fp(); g_sink = a + 8; }

// 0x18DD20: this=ECX, caller-pop.
void C_vt_003B1204::Func_18DD20() { g_sink = m_2464; g_fp(); g_sink = m_2410; g_sink = m_2464; }

C_vt_003B11A0 g_a;
C_vt_003B1204 g_b;
void *volatile harness_escape[] = { &g_a, &g_b, &g_hud, &g_raceState };
static CVec4 g_out;
static int g_ints[4];

extern "C" __declspec(dllexport) void HarnessEntry(C_vt_003B11A0 *a, C_vt_003B1204 *b, CRacer *r, int id, short stamp, CgsID cid)
{
    a->Slot2();
    a->Slot3(0);
    g_out = a->Slot5();
    g_sink = a->Slot6();
    b->Slot5((int)g_ints);
    b->Slot3(0);
    g_sink = IsRacerIdFree(r, id, stamp);
    a->SetCar(cid);
}
