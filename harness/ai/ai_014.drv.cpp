// Harness driver for src/ai/ai_014.cpp: call sites shaped like the originals, stand-ins for the
// callees that are not decompiled.
#include "ai/aiavoidance.h"
#include "ai/aituning.h"
#include "ai/aidriver.h"
#include "game/racers.h"
#include "audio/sound3d.h"
#include "vehicle/vehiclemodel.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"

static void (*volatile g_fp)();
volatile int g_sink;
static volatile int g_s;
int g_x, g_sh;

CRaceState      g_raceState;            // 0x0073A184
CAITuning       g_aiTuning;             // 0x0047A140
CRacerSlotRec   g_slotCars[8];          // 0x0064B380
CTrafficDriver  g_trafficDrivers[64];   // 0x00625FB0
CTrafficFrame   g_trafficFrames[64];    // 0x00642C10
unsigned char   g_aiNearCarIds[6][25];  // 0x006499F8
unsigned char   g_aiNearCarCount[8];    // 0x00649B36
// g_aiRiskScale: defined in src/ai/ai_014.cpp (tools/datadefs.py)
int g_ai3F72C4 = -1, g_ai3F72C8 = -1, g_ai3F72CC = -1, g_ai3F72D0 = -1, g_ai3F72D4 = -1;

extern "C" __declspec(naked) void _ftol2()
{
    __asm
    {
        fistp   qword ptr [esp - 8]
        mov     eax, [esp - 8]
        mov     edx, [esp - 4]
        xor     ecx, ecx
        ret
    }
}

// 0x16C4B0: this=ESI.
void CB3AIAvoidance::GenerateTarget()
{
    m_460.x = 1.0f;
    g_fp();
    m_470.x = 2.0f;
    g_fp();
    m_480 = 3.0f;
}

// 0x170260: this=EBX (two longer-lived locals take ESI/EDI).
void CB3AIAvoidanceMap::CalculateCarPositionInMap()
{
    int a = g_x, b = g_sh;
    g_fp();
    m_444 = (float)a;
    g_s = b;
    g_fp();
    m_448 = (float)(a + b);
    g_s = a;
    g_s = b;
}

// 0x16F6C0: this on the stack, ret 4.
void CB3AIAvoidanceMap::CheckNoGoZones()
{
    CONV_STACK_THIS();
    g_fp();
    m_450 = 1.0f;
}

// 0x16EC70: this=EDI (a local with more uses takes ESI).
void CB3AIAvoidanceMap::CheckCrashingTraffic()
{
    int x = g_s;
    g_fp();
    m_00.x = (float)x;
    g_fp();
    m_10.x = (float)x * 2.0f + (float)(int)this->m_racer;
    g_s = x;
    g_s = x + 1;
}

// 0x16E5E0: this=ESI, six stack args, ret 0x18.
void CB3AIAvoidanceMap::AddBox(const CMatrix *m, const CVec4 &v, bool a, int b, int kind, const CVec4 *box)
{
    CONV_STACK(m); CONV_STACK_ASM(v); CONV_STACK(a); CONV_STACK(b); CONV_STACK(kind); CONV_STACK(box);
    g_fp();
    m_20.x = m->row[0].x + v.x + box->x;
    g_fp();
    m_30.x = (float)(a + b + kind);
}

// 0x16FCD0: this=ECX, channel=EDX (kept), three stack args, ret 0xC.
void __fastcall CB3AIAvoidanceMap::GetChannelRisk(int channel, float *a, float *b, float *c)
{
    CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    *a = (float)m_a[channel];
    *b = (float)m_b[channel];
    *c = (float)m_c[channel];
}
typedef void (__fastcall CB3AIAvoidanceMap::*PFN_GetChannelRisk)(int, float *, float *, float *);
PIN_METHOD(CB3AIAvoidanceMap, GetChannelRisk, PFN_GetChannelRisk);

// 0x1742F0: from=EAX, lane and to on the stack, ret 8, result XMM0 (clobbers XMM0-XMM3).
float __stdcall AILaneLength(unsigned short from, CAISegHolder *lane, unsigned short to)
{
    CONV_STACK(lane); CONV_STACK(to);
    g_s = from;
    XmmBusy4();
    g_s = (int)lane + to;
    return (float)g_s;
}
// 0x175390: seg=EAX, lane=ECX, two stack args, ret 8.
void __stdcall AILanePoint(unsigned short seg, CAISegHolder *lane, int side, CVec4 *out)
{
    CONV_STACK(side); CONV_STACK(out);
    g_s = seg;
    g_s = 1 << (int)lane;
    XmmBusy4();
    out->x = (float)side;
}
// 0x174880: lane=ECX, two stack args, ret 8.
void __stdcall AILaneRight(CAISegHolder *lane, unsigned short seg, CVec4 *out)
{
    CONV_STACK(seg); CONV_STACK(out);
    g_s = 1 << (int)lane;
    XmmBusy4();
    out->x = (float)seg;
}

// 0x16A9F0: ECX is the only register convprobe saw read.
void AIResetShared()
{
    g_fp();
    g_s = 1;
}
// 0x18D020: self=EAX.
void ResetModelState(C_vt_003B1204 *self)
{
    g_s = (int)self;
    g_fp();
}

// Stand-in so the polymorphic class's vtable stays alive.
bool C_vt_003B1204::Slot0() { return false; }
void C_vt_003B1204::Slot1() {}
void C_vt_003B1204::Slot2() {}
void C_vt_003B1204::Slot3(int) {}
void C_vt_003B1204::Slot4() {}
CVec4 C_vt_003B1204::Slot5() { CVec4 v; v.v = _mm_setzero_ps(); return v; }
int C_vt_003B1204::Slot6() { return 0; }
bool C_vt_003B1204::Slot7() { return true; }
void C_vt_003B1204::Slot8(bool) {}

extern "C" __declspec(dllexport) void HarnessEntry(CB3AIAvoidance *av, C_vt_003B1204 *drv, CAISegHolder *lane,
                                                    unsigned short seg, const CVec4 *pos, float *a, float *b, float *c, int k)
{
    if (k == 0)
        ResetAIDriver(drv);                         // 0x1A9EC0 (esi = driver)
    if (!av->Prepare())                             // 0x16AAA8: ecx = avoidance
        return;
    av->Update();                                   // 0x16AADD: eax = avoidance
    g_sink = av->CalcRiskOfPosition(lane, seg, pos, a, b, c);   // 0x16ABC4
}
