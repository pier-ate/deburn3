// Harness driver for src/ai/ai_014.cpp: call sites shaped like the originals, stand-ins for the
// callees that are not decompiled.
#include "ai/aiavoidance.h"
extern const float g_k384208 = 1.5258789e-05f;  // 0x00384208 (rdataconst.h)
extern const float g_k3A2808 = 500.0f;  // 0x003A2808 (rdataconst.h)
extern const float g_k3A7F34 = 10.0f;   // 0x003A7F34 (rdataconst.h)
#include "ai/aituning.h"
#include "ai/aidriver.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "vehicle/vehiclemodel.h"
#include "race/flowrecord.h"
#include "ai/airoad.h"
#include "hud/racestate.h"
#include "common/align.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"

static void (*volatile g_fp)();
volatile int g_sink;
static volatile int g_s;
int g_x, g_sh;

CRaceState      g_raceState;            // 0x0073A184
extern CAITuning g_aiTuning;             // 0x0047A140
CRacerSlotRec   g_slotCars[8];          // 0x0064B380
CB3TrafficVehicle  g_trafficDrivers[64];   // 0x00625FB0
CTrafficFrame   g_trafficFrames[64];    // 0x00642C10
unsigned char   g_aiNearCarIds[6][25];  // 0x006499F8
unsigned char   g_aiNearCarCount[8];    // 0x00649B36
// g_aiRiskScale: defined in src/ai/ai_014.cpp (tools/datadefs.py)
int g_pickupState[10];                  // 0x0073A164
CFlowCar       *g_flowCars[64];         // 0x00731E90
int             g_hudCarCount;          // 0x00731F9C
CRoadSeg        g_roadSegs[256];        // 0x0060EA2C
CVec4           g_vecUp;                // 0x0040A8C0
void *volatile harness_escape[] = { g_roadSegs, &g_vecUp };
// esc690 (tools/escadd.py --each): g_aiTuning escapes as in the whole-program link (AddBox 0x16E5E0 96 -> 80,
// nothing else moves); g_k3A2808 and g_ai3F72D4 must stay unescaped (each loses a MATCH: 0x16D200, 0x1705F0).
void *volatile g_escAi690[] = { &g_aiTuning };
extern int g_ai3F72D4;  extern int g_ai3F72D0;  extern int g_ai3F72CC;  extern int g_ai3F72C8;  extern int g_ai3F72C4;

// 0x59840 (hud_013, matching): leaf, this=EAX, result XMM0.
extern inline __declspec(noinline) float CPlayerCar::GetSpeed() const { return speed; }

// 0x16E5E0: this=ESI, six stack args, ret 0x18. (p552: the real body promoted out of B3_MVP costs
// CheckTraffic 0x16EA40 its match: the loop counter lands in ESI instead of EDI.)
// esc467: the real body is in src/ai/ai_014.cpp (CheckTraffic/AddTrafficCars keep their MATCH).

// 0x16FCD0 GetChannelRisk: real body in src/ai/ai_014.cpp.
typedef void (__fastcall CB3AIAvoidanceMap::*PFN_GetChannelRisk)(int, float *, float *, float *);
PIN_METHOD(CB3AIAvoidanceMap, GetChannelRisk, PFN_GetChannelRisk);

// c1x: the road callees (RoadStepFind 0x175190, StepSeg 0x175250, AILaneLength 0x1742F0, AILanePoint 0x175390, AILaneRight 0x174880,
// KeyNodeFlags 0x174050, Point 0x174740, ..) are the real src/ai/ai_016.cpp now: ai_014.sweep.cpp.

// 0x16A9F0: ECX is the only register convprobe saw read.
// esc186: kept opaque although both are leaves in the game: they write globals (0x3F7290, 0x3F72D8, 0x3F72C0,
// g_aiRandom) / the model's fields, and LEAF_CLOBBER without those stores cost 0x1705F0 8->55.
void AIResetShared()
{
    g_fp();
    g_s = 1;
}
// 0x18D020: self=EAX.
void ResetModelState(CB3AICar *self)
{
    g_s = (int)self;
    g_fp();
}

// Stand-in so the polymorphic class's vtable stays alive.
bool CB3AICar::Slot0() { return false; }
void CB3AICar::Slot1() { ASM_OPAQUE();   /* esc35: original is opaque (calls asm, tools/standinaudit.py) */}
void CB3AICar::Slot2() {}
void CB3AICar::Slot3(int) {}
void CB3AICar::Slot4() {}
CVec4 CB3AICar::Slot5() { CVec4 v; v.v = _mm_setzero_ps(); return v; }
int CB3AICar::Slot6() { return 0; }
bool CB3AICar::Slot7() { return true; }
void CB3AICar::Slot8(bool) {}

static volatile float g_sinkF;
extern "C" __declspec(dllexport) void HarnessEntry(CB3AIAvoidance *av, CB3AICar *drv, CAISegHolder *lane,
                                                    unsigned short seg, const CVec4 *pos, float *a, float *b, float *c, int k)
{
    if (k == 4) {
        g_sinkF = av->FreeSpaceAt(seg);             // 0x16C76F: this=EAX, index=ECX
        g_sinkF = av->CoverValueAt(seg);            // 0x16CCCC
    }
    if (k == 3)
        av->CalculateCarPositionInMap();            // 0x16D37F: ebx = map
    if (k == 2)
        av->CheckCrashingTraffic();                 // 0x16D407: edi = map
    if (k == 1)
        g_sink = AIFindBestChannel(av);              // 0x16CDAF: push esi
    if (k == 0)
        ResetAIDriver(drv, k);                       // 0x1A9EC0 (esi = driver)
    if (!av->Prepare())                             // 0x16AAA8: ecx = avoidance
        return;
    av->Update();                                   // 0x16AADD: eax = avoidance
    g_sink = av->CalcRiskOfPosition(lane, seg, pos, a, b, c);   // 0x16ABC4
    av->AddSpan((CRoadSeg *)lane, seg, (signed char)k, *a, *b);    // 0x16F795 (this=EBX, seg=EAX, node=EDX)
}
